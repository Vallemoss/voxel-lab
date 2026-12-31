// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/Renderer.hpp"
#include "HorizonRenderer.hpp"
#include "PackedHorizonVertex.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "HorizonFog.hpp"
#include "render/geometry/Frustum.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <algorithm>
#include <limits>
#include <cstddef>
namespace {
void release(GpuHorizonTile& tile) {
 glDeleteVertexArrays(1,&tile.vao);glDeleteBuffers(1,&tile.vbo);if(!tile.exactVoxels)glDeleteBuffers(1,&tile.ebo);tile={};
}
// All exact VAOs reference this one renderer-owned element buffer.
// Growing its storage keeps the GL name and the entire old prefix valid.
bool bindQuadBuffer(RendererState& r,std::size_t count){
 if(!r.horizonQuadBuffer)glGenBuffers(1,&r.horizonQuadBuffer);
 if(!r.horizonQuadBuffer)return false;
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,r.horizonQuadBuffer);
 if(count<=r.horizonIndexCapacity)return true;
 std::size_t capacity=std::max<std::size_t>(6,r.horizonIndexCapacity);
 while(capacity<count)capacity*=2;
 std::vector<std::uint32_t> pattern(capacity);
 for(std::size_t i=0;i<capacity;i+=6)
  for(unsigned j=0;j<6;++j)pattern[i+j]=std::uint32_t(i/6*4+HorizonQuad[j]);
 glBufferData(GL_ELEMENT_ARRAY_BUFFER,capacity*sizeof(std::uint32_t),pattern.data(),GL_STATIC_DRAW);
 if(glGetError()!=GL_NO_ERROR)return false;
 r.horizonIndexCapacity=capacity;
 return true;
}
bool upload(RendererState& r,GpuHorizonTile& target,const HorizonTile& tile) {
 const auto& mesh=tile.mesh;
 GpuHorizonTile next;
 next.exactVoxels=mesh.exactVoxels;
 glGenVertexArrays(1,&next.vao);
 glGenBuffers(1,&next.vbo);
 if(!next.vao||!next.vbo){release(next);return false;}
 glBindVertexArray(next.vao);
 glBindBuffer(GL_ARRAY_BUFFER,next.vbo);
 try{
  if(mesh.exactVoxels){
   auto packet=packExactTile(mesh);
   if(!packet||!bindQuadBuffer(r,mesh.indices.size())){release(next);return false;}
   next.ebo=r.horizonQuadBuffer;
   next.solidCount=packet->indexCounts[0];
   next.lavaCount=packet->indexCounts[1];
   next.waterCount=packet->indexCounts[2];
   next.bytes=packet->vertices.size()*sizeof(PackedHorizonVertex);
   glBufferData(GL_ARRAY_BUFFER,next.bytes,packet->vertices.data(),GL_STATIC_DRAW);
  }else{
   glGenBuffers(1,&next.ebo);
   if(!next.ebo){release(next);return false;}
   std::vector<std::uint32_t> indices;indices.reserve(mesh.indices.size());
   for(unsigned bucket=0;bucket<3;++bucket){const auto first=indices.size();
    for(std::size_t i=0;i+2<mesh.indices.size();i+=3){const auto material=(mesh.vertices[mesh.indices[i]].flags>>3)&255u;const auto kind=material==14?2u:material==15?1u:0u;if(kind==bucket)indices.insert(indices.end(),mesh.indices.begin()+i,mesh.indices.begin()+i+3);}
    if(bucket==0)next.solidCount=indices.size()-first;else if(bucket==1)next.lavaCount=indices.size()-first;else next.waterCount=indices.size()-first;
   }
   next.bytes=mesh.vertices.size()*sizeof(HorizonVertex)+indices.size()*sizeof(std::uint32_t);
   glBufferData(GL_ARRAY_BUFFER,mesh.vertices.size()*sizeof(HorizonVertex),mesh.vertices.data(),GL_STATIC_DRAW);
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,next.ebo);
   glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(std::uint32_t),indices.data(),GL_STATIC_DRAW);
  }
 }catch(...){release(next);throw;}
 next.splitRanges=true;
 if(mesh.exactVoxels){
  glVertexAttribPointer(1,3,GL_SHORT,GL_FALSE,sizeof(PackedHorizonVertex),nullptr);
  glVertexAttribPointer(2,2,GL_UNSIGNED_SHORT,GL_FALSE,sizeof(PackedHorizonVertex),reinterpret_cast<const void*>(offsetof(PackedHorizonVertex,u)));
  glVertexAttribIPointer(3,1,GL_UNSIGNED_SHORT,sizeof(PackedHorizonVertex),reinterpret_cast<const void*>(offsetof(PackedHorizonVertex,flags)));
 }else{
  glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),nullptr);
  glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),reinterpret_cast<const void*>(offsetof(HorizonVertex,u)));
  glVertexAttribIPointer(3,1,GL_UNSIGNED_INT,sizeof(HorizonVertex),reinterpret_cast<const void*>(offsetof(HorizonVertex,flags)));
 }
 glEnableVertexAttribArray(1);glEnableVertexAttribArray(2);glEnableVertexAttribArray(3);
 glVertexAttribI4ui(0,0,0,0,0);glBindVertexArray(0);
 if(glGetError()!=GL_NO_ERROR){release(next);return false;}
 next.exactVoxels=mesh.exactVoxels;next.exteriorHeightfield=!mesh.volumetric&&!mesh.exactVoxels;next.step=mesh.step;next.serial=tile.serial;next.bounds=mesh.bounds;next.count=mesh.indices.size();
 const auto translation=worldToRenderPoint({double(mesh.chunkX)*16,0,double(mesh.chunkZ)*16});
 translateBounds(mesh.bounds,translation,next.renderBounds);
 auto model=glm::translate(glm::mat4(1),glm::vec3(translation[0],translation[1],translation[2]));
 if(mesh.exactVoxels)model=glm::scale(model,glm::vec3(1.f/80));
 std::copy_n(glm::value_ptr(model),16,next.model.begin());next.placementReady=true;
 release(target);target=next;return true;
}
}
bool updateHorizonRenderer(RendererState& r,const TerrainSettings& settings,GridPosition detailedCenter,
 const std::array<double,3>& eye,int radius,std::size_t budget,double elapsedSeconds) {
 if(budget==0||budget>64)return false;
 for(double coordinate:eye)if(!std::isfinite(coordinate)||coordinate<std::numeric_limits<int>::min()+1024.0||coordinate>std::numeric_limits<int>::max()-1024.0)return false;
 const auto chunk=splitBlockPosition({int(std::floor(eye[0]+0.5)),0,int(std::floor(eye[2]+0.5))}).chunk;
 auto& c=r.horizon;
 int surface=0;
 if(hasSignedTerrain(settings.profile)&&sampleTerrainHeight(settings,int(std::floor(eye[0]+.5)),int(std::floor(eye[2]+.5)),surface)){
  double depth=surface-eye[1];r.cameraUnderground=r.cameraUnderground?depth>4:depth>8;
 }else r.cameraUnderground=false;
 c.wantVolume=c.exactVoxels||r.cameraUnderground;
 const bool changed=c.wantVolume!=c.volumeMode||!c.initialized||c.centerX!=chunk.x||c.centerZ!=chunk.z||c.radius!=radius||c.settings.seed!=settings.seed||c.settings.profile!=settings.profile||c.settings.minimumSurfaceY!=settings.minimumSurfaceY||c.settings.maximumSurfaceY!=settings.maximumSurfaceY;
 const auto previousRevision=c.revision;
 c.spareBudget=c.exactVoxels?16u*1024*1024:0;
 if(!requestHorizon(c,settings,chunk.x,chunk.z,radius))return false;
 if(changed||previousRevision!=c.revision)for(auto it=r.horizonMeshes.begin();it!=r.horizonMeshes.end();) {
  if(!c.tiles.contains(it->first)){release(it->second);it=r.horizonMeshes.erase(it);}else ++it;
 }
 r.flight.clock+=std::max(0.,elapsedSeconds);
 if(c.exactVoxels) r.flight.prioritize(c);
 const auto first=c.cursor;
 if(r.asyncHorizonEnabled){
  try{
   if(!r.horizonWorker)r.horizonWorker=std::make_unique<HorizonWorker>(c.exactVoxels?exactWorkerCount():1,c.exactVoxels?8:2);
   if(r.horizonDispatchRevision!=c.revision){r.horizonCancelledJobs+=r.horizonWorker->discardIncompatible(c,c.source);r.horizonDispatchRevision=c.revision;r.horizonDispatchCursor=c.cursor;r.horizonInFlight=r.horizonWorker->pendingKeys();}
   for(std::size_t polled=0;polled<budget;++polled){
    auto result=r.horizonWorker->poll();if(!result)break;
    r.horizonSampledColumns+=result->mesh.columnsSampled;r.horizonCachedColumns+=result->mesh.generatedColumnCacheHits;
    r.horizonWorkerBuildMilliseconds+=result->buildMilliseconds;++r.horizonCompletedJobs;
    r.horizonInFlight.erase(result->key);
    if(!horizonResultCompatible(*result,c,c.source)){++r.horizonStaleJobs;continue;}
    if(!result->mesh.ready)return false;
    if(!commitAvailableHorizonMesh(c,{result->key,result->step},c.revision,std::move(result->mesh))){++r.horizonStaleJobs;continue;}
    if(result->revision!=c.revision)++r.horizonReusedJobs;
   }
   std::size_t submitted=0;r.horizonDispatchCursor=c.cursor;
   while(submitted<budget&&r.horizonDispatchCursor<c.queue.size()&&r.horizonWorker->outstanding()<r.horizonWorker->capacity()){
    auto request=c.queue[r.horizonDispatchCursor];
    if(r.horizonInFlight.contains(request.key)){++r.horizonDispatchCursor;continue;}
    auto snapshot=c.source?snapshotHorizonSource(*c.source,request.key,false):nullptr;
    if(!r.horizonWorker->submit({request.key,request.step,c.volumeMode,c.revision,c.settings,std::move(snapshot),c.editRevision,c.source,c.exactVoxels}))break;
    r.horizonInFlight.insert(request.key);++r.horizonDispatchCursor;++submitted;
   }
  }catch(...){return false;}
 }else if(advanceHorizon(c,budget)==HorizonProgress::Failed)return false;
 try{
  for(std::size_t i=first;i<c.cursor;++i){
   const auto key=c.queue[i].key;auto [it,inserted]=r.horizonMeshes.try_emplace(key);
   if(!upload(r,it->second,c.tiles.at(key))){if(inserted)r.horizonMeshes.erase(it);return false;}
   c.tiles.at(key).uploadedBytes=it->second.bytes;
   if(!r.retainHorizonCpuPayload){auto& mesh=c.tiles.at(key).mesh;std::vector<HorizonVertex>{}.swap(mesh.vertices);std::vector<std::uint32_t>{}.swap(mesh.indices);}
  }
 }catch(const std::bad_alloc&){return false;}
 // Presented coverage is a certificate over ownership stamps. A static
 // camera with unchanged CPU/GPU owners need not rescan thousands of tiles.
 std::uint64_t nativeStamp=0;
 for(const auto& [key,current]:r.volumeColumnRevisions){
  const auto committed=r.volumeCommittedRevisions.find(key);
  for(auto value:{std::uint64_t(std::uint32_t(key[0])),std::uint64_t(std::uint32_t(key[1])),current,committed==r.volumeCommittedRevisions.end()?UINT64_MAX:committed->second})nativeStamp=(nativeStamp^value)*1099511628211ull;
 }
 const std::array<std::uint64_t,8> inspection{c.revision,c.serial,c.cursor,c.editRevision,r.volumeRevision,nativeStamp,r.volumeColumns.size(),r.horizonMeshes.size()};
 if(!r.horizonInspectionStamp||*r.horizonInspectionStamp!=inspection||r.inspectedHorizonSource!=c.source||r.inspectedNativeSource!=r.volumeSource){
 r.horizonCoverage=inspectHorizonCoverage(c,[&](HorizonKey key)->std::optional<HorizonUploadStamp>{
  auto it=r.horizonMeshes.find(key);if(it==r.horizonMeshes.end())return {};
  const auto& tile=it->second;return HorizonUploadStamp{tile.serial,tile.step,!tile.exteriorHeightfield,bool(tile.vao&&tile.vbo&&tile.ebo)};
 },[&](HorizonKey key){return currentVolumeColumn(r,key,settings,c.source);});
  r.horizonInspectionStamp=inspection;r.inspectedHorizonSource=c.source;r.inspectedNativeSource=r.volumeSource;++r.horizonCoverageInspections;
 }
 const double y0=std::max(hasSignedTerrain(settings.profile)?double(WorldMinimumY)-0.5:double(detailedCenter.y*32)-0.5,double(detailedCenter.y*32)-0.5);
 const double y1=std::min(hasSignedTerrain(settings.profile)?double(WorldMaximumY)+0.5:double((detailedCenter.y+2)*32)-0.5,double((detailedCenter.y+2)*32)-0.5);
 const auto low=worldToRenderPoint({((double(detailedCenter.x)-1.0)*32)-0.5,y0,((double(detailedCenter.z)-1.0)*32)-0.5});
 const auto high=worldToRenderPoint({((double(detailedCenter.x)+1.0)*32)-0.5,y1,((double(detailedCenter.z)+1.0)*32)-0.5});
 for(int i=0;i<3;++i){r.detailedMin[i]=float(low[i]);r.detailedMax[i]=r.meshes.empty()?r.detailedMin[i]:float(high[i]);}
 const double nearDistance=std::min({eye[0]-(double(detailedCenter.x)-1.0)*32+0.5,(double(detailedCenter.x)+1.0)*32-0.5-eye[0],eye[2]-(double(detailedCenter.z)-1.0)*32+0.5,(double(detailedCenter.z)+1.0)*32-0.5-eye[2]});
 const float limit=horizonFogLimit(radius,verifiedResidentHorizonCoverage(r.horizonCoverage),eye[0]-chunk.x*16.0,eye[2]-chunk.z*16.0,nearDistance,c.exactVoxels);
 r.flight.reset(radius);
 if(c.spareBudget)r.flight.retention+=16;
 r.flight.oldest=0;
 r.flight.lastWait=0;
 for(auto i=first;i<c.cursor;++i){
  auto entry=r.flight.since.extract(c.queue[i].key);
  if(entry)r.flight.lastWait=std::max(r.flight.lastWait,r.flight.clock-entry.mapped());
 }
 for(const auto& item:r.flight.since)r.flight.oldest=std::max(r.flight.oldest,r.flight.clock-item.second);
 if(c.exactVoxels){
  for(auto i=c.cursor;i<c.queue.size();++i){
   const auto key=c.queue[i].key;
   if(!currentVolumeColumn(r,key,settings,c.source))r.flight.exclude(key,eye[0],eye[2]);
  }
 }
 r.horizonFogEnd=approachHorizonFog(r.horizonFogEnd,limit,elapsedSeconds);
 for(int i=0;i<4;++i){
  const float bound=c.exactVoxels?r.flight.ready[i]:limit;
  r.flight.visible[i]=approachHorizonFog(r.flight.visible[i],bound,elapsedSeconds);
 }
 r.horizonEnabled=true;r.farPlane=c.exactVoxels?float(std::hypot((radius+2)*16.*std::sqrt(2.),513.)+16):float((radius+3)*16);return true;
}
void drawHorizon(const RendererState& r,const Frustum& frustum,RenderCounters& counters) {
 const bool culling=glIsEnabled(GL_CULL_FACE)==GL_TRUE;
 glDisable(GL_CULL_FACE);
 glUniform1i(r.distantLocation,GL_TRUE);
 glUniform3fv(r.detailMinLocation,1,r.detailedMin.data());glUniform3fv(r.detailMaxLocation,1,r.detailedMax.data());
 counters.horizonGpuBytes+=r.horizonIndexCapacity*sizeof(std::uint32_t);
 for(const auto& [key,tile]:r.horizonMeshes) {
  counters.horizonGpuBytes+=tile.bytes;
  if(!r.horizon.inView(key))continue;
  if(drawNativeColumn(r,key))continue;
  Bounds3 bounds=tile.renderBounds;std::array<float,16> fallback;
  const float* model=tile.model.data();
  if(!tile.placementReady){
   // Development fixtures may supply handles without the production uploader.
   const auto translated=worldToRenderPoint({double(key[0])*16,0,double(key[1])*16});
   translateBounds(tile.bounds,translated,bounds);
   const auto transform=glm::translate(glm::mat4(1),glm::vec3(translated[0],translated[1],translated[2]));
   std::copy_n(glm::value_ptr(transform),16,fallback.begin());model=fallback.data();
  }
  if(r.frustumCullingEnabled&&bounds.present&&!mayIntersectFrustum(frustum,bounds))continue;
  // The detailed box only clips columns that still use the region fallback.
  if(!r.meshes.empty())glUniform3fv(r.detailMaxLocation,1,
      publishedVolumeColumn(r,key)?r.detailedMin.data():r.detailedMax.data());
  glUniformMatrix4fv(r.modelLocation,1,GL_FALSE,model);
  glUniform1i(r.exteriorLocation,tile.exteriorHeightfield);
  const auto count=tile.splitRanges?tile.solidCount:tile.count;if(!count)continue;
  ++counters.horizonTilesSubmitted;counters.horizonTriangles+=count/3;
  glBindVertexArray(tile.vao);glDrawElements(GL_TRIANGLES,GLsizei(count),GL_UNSIGNED_INT,nullptr);recordIndexedDraw(counters,count);
 }
 glUniform1i(r.exteriorLocation,GL_FALSE);glUniform1i(r.distantLocation,GL_FALSE);
 if(culling)glEnable(GL_CULL_FACE);
}
void releaseHorizonRenderer(RendererState& r) {
 r.horizonWorker.reset();r.horizonInFlight.clear();r.horizonDispatchRevision=0;r.horizonDispatchCursor=0;
 for(auto& [key,tile]:r.horizonMeshes){(void)key;release(tile);}
 glDeleteBuffers(1,&r.horizonQuadBuffer);
 r.horizonQuadBuffer=0;r.horizonIndexCapacity=0;
 r.horizonMeshes.clear();r.horizon={};r.horizonCoverage={};r.horizonInspectionStamp.reset();r.inspectedHorizonSource=r.inspectedNativeSource=nullptr;r.horizonEnabled=false;r.horizonFogEnd=0;r.flight={};
}
