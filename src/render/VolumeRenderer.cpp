// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "VolumeRenderer.hpp"
#include "TerrainVisual.hpp"
#include "FluidRenderer.hpp"
#include "SceneSpace.hpp"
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
bool replace(std::vector<GpuChunkMesh>& meshes,const TerrainRegionSet& source,ChunkKey key,TerrainVisualCache* cache) {
 auto data=buildTerrainVisualMesh(source,{key[0],key[1],key[2]},cache);
 if(data.status!=SurfaceStatus::Ready||data.missingNeighborFaces)return false;
 auto fluids=buildFluidSurface(source,{key[0],key[1],key[2]},cache);
 if(!fluids.ready)return false;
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
}
bool volumeWindowReady(const RendererState& r,GridPosition center) {
 const auto target=r.volumeTarget.value_or(VisualColumnWindow{(center.x-1)*2,(center.x+1)*2-1,(center.z-1)*2,(center.z+1)*2-1});
 for(int z=target.minZ;z<=target.maxZ;++z)for(int x=target.minX;x<=target.maxX;++x)
  if(!r.volumeColumns.contains({x,z}))return false;
 return true;
}
bool updateVolumeRenderer(RendererState& r,const TerrainRegionSet& source,GridPosition center,const std::array<double,3>& eye,std::size_t budget,double cpuBudgetMilliseconds) {
 if(budget==0||budget>64||!std::isfinite(cpuBudgetMilliseconds)||cpuBudgetMilliseconds<0)return false;
 if(r.volumeCachingEnabled)r.volumeCpuCache.verticalBatching=true;
 if(r.exactRadiusChunks){r.volumeTarget=visualColumnWindow(eye,r.exactRadiusChunks);if(!r.volumeTarget)return false;}
 try {
  if(r.volumePendingKey&&!desired(r,*r.volumePendingKey,center)){release(r.volumePending);r.volumePendingKey.reset();}
  if(!r.volumePendingKey) {
   std::vector<HorizonKey> keys;
   const auto target=r.volumeTarget.value_or(VisualColumnWindow{(center.x-1)*2,(center.x+1)*2-1,(center.z-1)*2,(center.z+1)*2-1});
 for(int z=target.minZ;z<=target.maxZ;++z)for(int x=target.minX;x<=target.maxX;++x)
    if(!r.volumeColumns.contains({x,z}))keys.push_back({x,z});
   if(keys.empty()){
    for(auto it=r.volumeColumns.begin();it!=r.volumeColumns.end();)if(!desired(r,it->first,center)){release(it->second);it=r.volumeColumns.erase(it);}else ++it;
    return true;
   }
   auto distance=[&](auto k){return std::pow(k[0]*16.0+7.5-eye[0],2)+std::pow(k[1]*16.0+7.5-eye[2],2);};
   std::sort(keys.begin(),keys.end(),[&](auto a,auto b){return std::tuple{distance(a),a}<std::tuple{distance(b),b};});
   if(r.volumeColumns.size()>=(r.volumeTarget?MaximumExactColumns:32)){
    auto farthest=r.volumeColumns.end();
    for(auto it=r.volumeColumns.begin();it!=r.volumeColumns.end();++it)if(!desired(r,it->first,center)&&(farthest==r.volumeColumns.end()||distance(it->first)>distance(farthest->first)))farthest=it;
    if(farthest==r.volumeColumns.end())return false;
    release(farthest->second);r.volumeColumns.erase(farthest);
   }
   r.volumePendingKey=keys.front();r.volumeNextIndex=0;r.volumePreparedY.clear();r.volumePending.reserve(33);
   std::iota(r.volumeYOrder.begin(),r.volumeYOrder.end(),-16);
   std::stable_sort(r.volumeYOrder.begin(),r.volumeYOrder.end(),[&](int a,int b){return std::abs(a*16.0+7.5-eye[1])<std::abs(b*16.0+7.5-eye[1]);});
   r.volumeNextY=r.volumeYOrder.front();
  }
  const auto start=std::chrono::steady_clock::now();
  for(std::size_t n=0;n<budget&&r.volumeNextIndex<33;++n) {
   if(n&&cpuBudgetMilliseconds>0&&std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()>=cpuBudgetMilliseconds)break;
   auto k=*r.volumePendingKey;const int y=r.volumeYOrder[r.volumeNextIndex];
   if(!replace(r.volumePending,source,{k[0],y,k[1]},r.volumeCachingEnabled?&r.volumeCpuCache:nullptr))return false;
   r.volumePreparedY.insert(y);++r.volumeNextIndex;
   r.volumeNextY=r.volumeNextIndex<33?r.volumeYOrder[r.volumeNextIndex]:17;
  }
  if(r.volumeNextIndex==33) {
   auto [it,inserted]=r.volumeColumns.try_emplace(*r.volumePendingKey);
   if(!inserted)release(it->second);
   it->second.swap(r.volumePending);r.volumePendingKey.reset();
  }
  return true;
 }catch(const std::bad_alloc&){return false;}
}
bool refreshVolumeEdit(RendererState& r,const TerrainRegionSet& source,GridPosition block) {
 try {
  invalidateTerrainVisualCache(r.volumeCpuCache,block);
  WorldChanges changes;markBlockChanged(changes,block);
  for(auto key:changes.chunks) {
   HorizonKey column{key[0],key[2]};
   if(auto it=r.volumeColumns.find(column);it!=r.volumeColumns.end())if(!replace(it->second,source,key,r.volumeCachingEnabled?&r.volumeCpuCache:nullptr))return false;
   if(r.volumePendingKey==column&&r.volumePreparedY.contains(key[1]))if(!replace(r.volumePending,source,key,r.volumeCachingEnabled?&r.volumeCpuCache:nullptr))return false;
  }
  return true;
 }catch(const std::bad_alloc&){return false;}
}
void releaseVolumeRenderer(RendererState& r) {
 for(auto& [key,meshes]:r.volumeColumns){(void)key;release(meshes);}
 r.volumeColumns.clear();release(r.volumePending);r.volumePendingKey.reset();r.volumeCpuCache={};
}
