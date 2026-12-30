// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "VolumeRenderer.hpp"
#include "TerrainVisual.hpp"
#include "render/water/FluidRenderer.hpp"
#include "render/SceneSpace.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>
#include <new>
#include <chrono>
#include <numeric>
namespace {
bool desired(const RendererState& r,HorizonKey k,GridPosition center) {
 if(r.volumeTarget)return r.volumeTarget->contains(k);
 return k[0]>=(center.x-1)*2&&k[0]<(center.x+1)*2&&k[1]>=(center.z-1)*2&&k[1]<(center.z+1)*2;
}
void release(std::vector<GpuChunkMesh>& meshes){for(auto& mesh:meshes)releaseChunkMesh(mesh);meshes.clear();}
bool uploadPrepared(std::vector<GpuChunkMesh>& meshes,ChunkKey key,const ChunkMeshData& data,const FluidMeshData& fluids) {
 if(data.status!=SurfaceStatus::Ready||data.missingNeighborFaces||!fluids.ready)return false;
 GpuChunkMesh next;
 next.chunk={key[0],key[1],key[2]};
 const auto origin=worldToRenderPoint({double(key[0])*16,double(key[1])*16,double(key[2])*16});
 for(int axis=0;axis<3;++axis)next.translation[axis]=float(origin[axis]);
 if(!data.indices.empty()&&!uploadChunkMesh(next,data,key)){releaseChunkMesh(next);return false;}
 if(!uploadFluidMesh(next.fluid,fluids)){releaseChunkMesh(next);return false;}
 auto old=std::find_if(meshes.begin(),meshes.end(),[&](const auto& m){return samePosition(m.chunk,{key[0],key[1],key[2]});});
 if(old!=meshes.end()){releaseChunkMesh(*old);if(next.vao||next.fluid.vao)*old=next;else meshes.erase(old);}
 else if(next.vao||next.fluid.vao){try{meshes.push_back(next);}catch(...){releaseChunkMesh(next);throw;}}
 return true;
}
bool replace(std::vector<GpuChunkMesh>& meshes,const TerrainRegionSet& source,ChunkKey key,TerrainVisualCache* cache) {
 auto data=buildTerrainVisualMesh(source,{key[0],key[1],key[2]},cache);
 auto fluids=buildFluidSurface(source,{key[0],key[1],key[2]},cache);
 return uploadPrepared(meshes,key,data,fluids);
}
}
bool currentVolumeColumn(const RendererState& r,HorizonKey key,const TerrainSettings& settings,const TerrainRegionSet* source){
 if(!source||r.volumeSource!=source||!r.volumeSettings||!hasSignedTerrain(settings.profile))return false;
 const auto& actual=source->settings;
 if(actual.seed!=settings.seed||actual.profile!=settings.profile||actual.minimumSurfaceY!=settings.minimumSurfaceY||actual.maximumSurfaceY!=settings.maximumSurfaceY)return false;
 const auto& s=*r.volumeSettings;
 if(s.seed!=settings.seed||s.profile!=settings.profile||s.minimumSurfaceY!=settings.minimumSurfaceY||s.maximumSurfaceY!=settings.maximumSurfaceY)return false;
 return publishedVolumeColumn(r,key);
}
bool publishedVolumeColumn(const RendererState& r,HorizonKey key){
 if(!r.volumeColumns.contains(key))return false;
 // Outside the native window, prefer the exact tile with its own measured
 // skylight. Retain native coverage until the matching upload has landed.
 if(r.volumeTarget&&!r.volumeTarget->contains(key)&&r.horizonEnabled){
  const auto gpu=r.horizonMeshes.find(key);
  if(gpu!=r.horizonMeshes.end()&&gpu->second.exactVoxels&&gpu->second.vao&&gpu->second.vbo&&gpu->second.ebo){
   const auto cpu=r.horizon.tiles.find(key);
   if(cpu!=r.horizon.tiles.end()&&cpu->second.serial==gpu->second.serial)return false;
  }
 }
 auto current=r.volumeColumnRevisions.find(key),committed=r.volumeCommittedRevisions.find(key);
 return current!=r.volumeColumnRevisions.end()&&committed!=r.volumeCommittedRevisions.end()&&current->second==committed->second;
}
bool drawNativeColumn(const RendererState& r,HorizonKey key){
 if(!publishedVolumeColumn(r,key))return false;
 // A native copy can be ready before the lighting worker publishes its roof.
 // Keep the exact mesh with its baked sky until an edit requires native data.
 const auto& c=r.horizon;
 if(!r.occlusionReady || !r.horizonEnabled || !c.exactVoxels ||
    !c.inView(key) || c.source!=r.volumeSource || !horizonTileReady(c,key))return true;
 const auto it=r.horizonMeshes.find(key);
 if(it==r.horizonMeshes.end())return true;
 const auto& gpu=it->second;
 return !(gpu.exactVoxels && gpu.vao && gpu.vbo && gpu.ebo && gpu.serial==c.tiles.at(key).serial);
}
bool volumeWindowReady(const RendererState& r,GridPosition center) {
 const auto target=r.volumeTarget.value_or(VisualColumnWindow{(center.x-1)*2,(center.x+1)*2-1,(center.z-1)*2,(center.z+1)*2-1});
 for(int z=target.minZ;z<=target.maxZ;++z)for(int x=target.minX;x<=target.maxX;++x)
  if(!publishedVolumeColumn(r,{x,z}))return false;
 return true;
}
bool updateVolumeRenderer(RendererState& r,const TerrainRegionSet& source,GridPosition center,const std::array<double,3>& eye,std::size_t budget,double cpuBudgetMilliseconds) {
 if(budget==0||budget>64||!std::isfinite(cpuBudgetMilliseconds)||cpuBudgetMilliseconds<0)return false;
 if(r.volumeSource!=&source||!r.volumeSettings||r.volumeSettings->seed!=source.settings.seed||r.volumeSettings->profile!=source.settings.profile||r.volumeSettings->minimumSurfaceY!=source.settings.minimumSurfaceY||r.volumeSettings->maximumSurfaceY!=source.settings.maximumSurfaceY){releaseVolumeRenderer(r);r.volumeSource=&source;r.volumeSettings=source.settings;}
 if(r.volumeCachingEnabled)r.volumeCpuCache.verticalBatching=true;
 if(r.exactRadiusChunks){r.volumeTarget=visualColumnWindow(eye,r.exactRadiusChunks);if(!r.volumeTarget)return false;}
 try {
  r.nativeSnapshotMilliseconds=0;
  if(r.nativeWorker)if(auto result=r.nativeWorker->poll()){
   ++r.nativeCompletedJobs;r.nativeWorkerMilliseconds+=result->milliseconds;
   if(result->revision!=r.nativeEpoch||result->column!=r.volumePendingKey||!desired(r,result->column,center)){++r.nativeStaleJobs;}
   else{
    if(!result->ready)return false;
    r.volumeCpuCache.settings=source.settings;
    for(auto& [key,chunk]:result->cache.chunks)r.volumeCpuCache.chunks.insert_or_assign(key,std::move(chunk));
    r.volumeCpuCache.primedColumns+=result->cache.primedColumns;
    r.volumeCpuCache.sourceReads+=result->cache.sourceReads;
    if(!result->slices.empty()&&r.volumePendingKey==result->column)r.nativePreparedSlices=std::move(result->slices);
   }
  }
  if(r.volumePendingKey&&!desired(r,*r.volumePendingKey,center)){release(r.volumePending);r.volumePendingKey.reset();r.nativePreparedSlices.clear();}
  if(!r.volumePendingKey) {
   std::vector<HorizonKey> keys;
   const auto target=r.volumeTarget.value_or(VisualColumnWindow{(center.x-1)*2,(center.x+1)*2-1,(center.z-1)*2,(center.z+1)*2-1});
 for(int z=target.minZ;z<=target.maxZ;++z)for(int x=target.minX;x<=target.maxX;++x)
    if(!r.volumeColumns.contains({x,z}))keys.push_back({x,z});
   if(keys.empty()){
    for(auto it=r.volumeColumns.begin();it!=r.volumeColumns.end();)if(!desired(r,it->first,center)){r.volumeColumnRevisions.erase(it->first);r.volumeCommittedRevisions.erase(it->first);release(it->second);it=r.volumeColumns.erase(it);}else ++it;
    return true;
   }
   auto distance=[&](auto k){return std::pow(k[0]*16.0+7.5-eye[0],2)+std::pow(k[1]*16.0+7.5-eye[2],2);};
   std::sort(keys.begin(),keys.end(),[&](auto a,auto b){return std::tuple{distance(a),a}<std::tuple{distance(b),b};});
   if(r.volumeColumns.size()>=(r.volumeTarget?MaximumExactColumns:32)){
    auto farthest=r.volumeColumns.end();
    for(auto it=r.volumeColumns.begin();it!=r.volumeColumns.end();++it)if(!desired(r,it->first,center)&&(farthest==r.volumeColumns.end()||distance(it->first)>distance(farthest->first)))farthest=it;
    if(farthest==r.volumeColumns.end())return false;
    r.volumeColumnRevisions.erase(farthest->first);r.volumeCommittedRevisions.erase(farthest->first);release(farthest->second);r.volumeColumns.erase(farthest);
   }
   // The halo changes only when choosing a new pending column. Do not scan
   // thousands of cache entries again for every vertical slice.
   if(r.volumeCachingEnabled&&cpuBudgetMilliseconds>0){
    for(auto it=r.volumeCpuCache.chunks.begin();it!=r.volumeCpuCache.chunks.end();){
     const auto k=it->first;
     if(k[0]<target.minX-1||k[0]>target.maxX+1||k[2]<target.minZ-1||k[2]>target.maxZ+1)it=r.volumeCpuCache.chunks.erase(it);else ++it;
    }
   }
   r.nativePreparedSlices.clear();r.volumePendingKey=keys.front();r.volumeNextIndex=0;r.volumePreparedY.clear();r.volumePending.reserve(33);
   std::iota(r.volumeYOrder.begin(),r.volumeYOrder.end(),-16);
   std::stable_sort(r.volumeYOrder.begin(),r.volumeYOrder.end(),[&](int a,int b){return std::abs(a*16.0+7.5-eye[1])<std::abs(b*16.0+7.5-eye[1]);});
   r.volumeNextY=r.volumeYOrder.front();
  }
  // Prime one vertical column per live update, before a mesh can request its
  // five-column halo in one uninterruptible call. GPU ownership stays unchanged
  // until the complete 33-slice replacement is committed.
  if(r.volumeCachingEnabled&&!r.asyncNativeEnabled&&cpuBudgetMilliseconds>0&&hasSignedTerrain(source.settings.profile)) {
   const auto k=*r.volumePendingKey;
   for(auto d:{HorizonKey{0,0},HorizonKey{1,0},HorizonKey{-1,0},HorizonKey{0,1},HorizonKey{0,-1}}){
    bool complete=true;for(int y=-16;y<=16;++y)complete=complete&&r.volumeCpuCache.chunks.contains({k[0]+d[0],y,k[1]+d[1]});
    if(!complete){
     Chunk ignored;return readTerrainVisualChunk(source,{k[0]+d[0],0,k[1]+d[1]},ignored,&r.volumeCpuCache);
    }
   }
  }
  if(r.asyncNativeEnabled&&r.volumeCachingEnabled&&cpuBudgetMilliseconds>0&&hasSignedTerrain(source.settings.profile)&&r.nativePreparedSlices.empty()){
   if(!r.nativeWorker)r.nativeWorker=std::make_unique<NativeWorker>();
   if(!r.nativeWorker->outstanding()){
    const auto begin=std::chrono::steady_clock::now();auto k=*r.volumePendingKey;
    NativeBuildRequest request{k,r.nativeEpoch,snapshotHorizonSource(source,k)};request.meshes=true;
    request.cache.settings=source.settings;request.cache.verticalBatching=true;
    for(const auto& [key,chunk]:r.volumeCpuCache.chunks)if(std::abs(key[0]-k[0])+std::abs(key[2]-k[1])<=1)request.cache.chunks.emplace(key,chunk);
    r.nativeSnapshotMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
    if(!r.nativeWorker->submit(std::move(request)))return false;
   }
   return true;
  }
  const auto start=std::chrono::steady_clock::now();
  for(std::size_t n=0;n<budget&&r.volumeNextIndex<33;++n) {
   if(n&&cpuBudgetMilliseconds>0&&std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()>=cpuBudgetMilliseconds)break;
   auto k=*r.volumePendingKey;const int y=r.volumeYOrder[r.volumeNextIndex];
   const ChunkKey key{k[0],y,k[1]};
   if(r.nativePreparedSlices.empty()){
    if(!replace(r.volumePending,source,key,r.volumeCachingEnabled?&r.volumeCpuCache:nullptr))return false;
   }else{const auto& slice=r.nativePreparedSlices.at(y+16);if(!uploadPrepared(r.volumePending,key,slice.opaque,slice.fluid))return false;}
   r.volumePreparedY.insert(y);++r.volumeNextIndex;
   r.volumeNextY=r.volumeNextIndex<33?r.volumeYOrder[r.volumeNextIndex]:17;
  }
  if(r.volumeNextIndex==33) {
   auto [it,inserted]=r.volumeColumns.try_emplace(*r.volumePendingKey);
   if(!inserted)release(it->second);
   it->second.swap(r.volumePending);
   const auto revision=++r.volumeRevision;r.volumeColumnRevisions[*r.volumePendingKey]=revision;r.volumeCommittedRevisions[*r.volumePendingKey]=revision;
   r.nativePreparedSlices.clear();r.volumePendingKey.reset();
  }
  return true;
 }catch(const std::bad_alloc&){return false;}
}
bool refreshVolumeEdit(RendererState& r,const TerrainRegionSet& source,GridPosition block) {
 try {
  ++r.nativeEpoch;r.nativePreparedSlices.clear();invalidateTerrainVisualCache(r.volumeCpuCache,block);
  WorldChanges changes;markBlockChanged(changes,block);
  std::set<HorizonKey> affected;
  for(auto key:changes.chunks){HorizonKey column{key[0],key[2]};if(r.volumeColumns.contains(column)){affected.insert(column);r.volumeColumnRevisions[column]=++r.volumeRevision;r.volumeCommittedRevisions.erase(column);}}
  for(auto key:changes.chunks) {
   HorizonKey column{key[0],key[2]};
   if(auto it=r.volumeColumns.find(column);it!=r.volumeColumns.end())if(!replace(it->second,source,key,r.volumeCachingEnabled?&r.volumeCpuCache:nullptr))return false;
   if(r.volumePendingKey==column&&r.volumePreparedY.contains(key[1]))if(!replace(r.volumePending,source,key,r.volumeCachingEnabled?&r.volumeCpuCache:nullptr))return false;
  }
  for(auto column:affected)r.volumeCommittedRevisions[column]=r.volumeColumnRevisions[column];
  return true;
 }catch(const std::bad_alloc&){return false;}
}
bool refreshVolumeFluids(RendererState& r,const TerrainRegionSet& source,std::span<const GridPosition> edits){
 try{
  if(edits.empty())return true;
  ++r.nativeEpoch;r.nativePreparedSlices.clear();
  WorldChanges changes;
  for(auto p:edits){markBlockChanged(changes,p);invalidateTerrainVisualCache(r.volumeCpuCache,p);}
  const auto replaceFluid=[&](std::vector<GpuChunkMesh>& meshes,ChunkKey key){
   auto data=buildFluidSurface(source,{key[0],key[1],key[2]},r.volumeCachingEnabled?&r.volumeCpuCache:nullptr);
   if(!data.ready)return false;
   GpuFluidMesh fresh;if(!uploadFluidMesh(fresh,data))return false;
   auto found=std::find_if(meshes.begin(),meshes.end(),[&](const auto& m){return samePosition(m.chunk,{key[0],key[1],key[2]});});
   if(found==meshes.end()){
    if(!fresh.vao)return true;
    GpuChunkMesh next;next.chunk={key[0],key[1],key[2]};next.fluid=fresh;
    const auto point=worldToRenderPoint({double(key[0])*16,double(key[1])*16,double(key[2])*16});
    for(int axis=0;axis<3;++axis)next.translation[axis]=float(point[axis]);
    meshes.push_back(next);
   }else{releaseFluidMesh(found->fluid);found->fluid=fresh;if(!found->vao&&!fresh.vao)meshes.erase(found);}
   return true;
  };
  std::set<HorizonKey> affected;
  for(auto key:changes.chunks){
   const HorizonKey column{key[0],key[2]};
   if(auto it=r.volumeColumns.find(column);it!=r.volumeColumns.end()){
    if(!replaceFluid(it->second,key))return false;
    affected.insert(column);
   }
   if(r.volumePendingKey==column&&r.volumePreparedY.contains(key[1])&&!replaceFluid(r.volumePending,key))return false;
  }
  for(auto column:affected){const auto revision=++r.volumeRevision;r.volumeColumnRevisions[column]=revision;r.volumeCommittedRevisions[column]=revision;}
  return true;
 }catch(const std::bad_alloc&){return false;}
}
void releaseVolumeRenderer(RendererState& r) {
 r.nativeWorker.reset();r.nativePreparedSlices.clear();++r.nativeEpoch;++r.volumeRevision;
 for(auto& [key,meshes]:r.volumeColumns){(void)key;release(meshes);}
 r.volumeColumns.clear();r.volumeColumnRevisions.clear();r.volumeCommittedRevisions.clear();r.volumeSource=nullptr;r.volumeSettings.reset();release(r.volumePending);r.volumePendingKey.reset();r.volumeCpuCache={};
}
