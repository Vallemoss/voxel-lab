// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "LocalLighting.hpp"
#include "render/PixelUploadGuard.hpp"
#include "render/Renderer.hpp"
#include "render/SceneSpace.hpp"
#include "world/Torch.hpp"
#include <chrono>
#include <climits>
#include <cmath>
namespace {
void parameters(GLenum target){
 glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(target,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(target,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
}
bool LocalLighting::uploadSkylight(RendererState& r,GridPosition center){
 PackedUpload packed;
 const auto c=splitBlockPosition(center).chunk;const ChunkKey eye{c.x,c.y,c.z};
 if(!skyPages){
  glGenTextures(1,&skyPages);glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,skyPages);parameters(GL_TEXTURE_2D_ARRAY);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_R8UI,16,256,SkylightCache::PageLimit,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,nullptr);
  glGenTextures(1,&skyIndex);glActiveTexture(GL_TEXTURE8);glBindTexture(GL_TEXTURE_3D,skyIndex);parameters(GL_TEXTURE_3D);
  glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
  glTexImage3D(GL_TEXTURE_3D,0,GL_R16UI,SkylightCache::IndexSide,SkylightCache::IndexSide,SkylightCache::IndexSide,0,GL_RED_INTEGER,GL_UNSIGNED_SHORT,nullptr);
 }
 glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,skyPages);
 for(auto key:skylight.dirty){const auto& p=skylight.pages.at(key);glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,p.slot,16,256,1,GL_RED_INTEGER,GL_UNSIGNED_BYTE,p.cells.data());}
 skylight.dirty.clear();
 if(!skyEyeChunk||*skyEyeChunk!=eye||skyMapping!=skylight.mappingRevision){
  constexpr int side=SkylightCache::IndexSide;
  const ChunkKey minimum{eye[0]-side/2,eye[1]-side/2,eye[2]-side/2};
  std::vector<std::uint16_t> index(side*side*side);
  for(const auto& [key,page]:skylight.pages){const int x=key[0]-minimum[0],y=key[1]-minimum[1],z=key[2]-minimum[2];
   if(x>=0&&x<side&&y>=0&&y<side&&z>=0&&z<side)index[x+side*(y+side*z)]=std::uint16_t(page.slot+1);
  }
  glActiveTexture(GL_TEXTURE8);glBindTexture(GL_TEXTURE_3D,skyIndex);glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,side,side,side,GL_RED_INTEGER,GL_UNSIGNED_SHORT,index.data());
  const auto m=worldToRenderPoint({minimum[0]*16.,minimum[1]*16.,minimum[2]*16.});r.cachedSkyMinimum={float(m[0]),float(m[1]),float(m[2])};
  skyEyeChunk=eye;skyMapping=skylight.mappingRevision;
 }
 r.cachedSkyPages=skyPages;r.cachedSkyIndex=skyIndex;r.cachedSkyReady=!skylight.pages.empty();glActiveTexture(GL_TEXTURE0);
 return glGetError()==GL_NO_ERROR;
}
int LocalLighting::highest(const TerrainRegionSet* source,const World& world,int x,int z){
 if(deferRoof&&roofCoverageRetained&&!roofPublicationNeeded&&publishedRoofs.size()==RoofSide*RoofSide){
  const auto dx=static_cast<long long>(x)-lastRoofMinimum.x,dz=static_cast<long long>(z)-lastRoofMinimum.z;
  if(dx>=0&&dx<RoofSide&&dz>=0&&dz<RoofSide)return publishedRoofs[dx+RoofSide*dz];
 }
 auto key=std::array{x,z};if(auto it=roofs.find(key);it!=roofs.end())return it->second;
 ++columnReads;
 struct RoofTimer{double& value;std::chrono::steady_clock::time_point begin=std::chrono::steady_clock::now();~RoofTimer(){value+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();}} timer{lastRoofMilliseconds};
 const int roof=sampleSkyRoofColumn(world,source,x,z);
 roofs.emplace(key,roof);return roof;
}
bool LocalLighting::update(RendererState& r,const World& world,const TerrainRegionSet* source,std::array<double,3> eye,bool held,bool dirty,double activeSeconds){
 const auto begin=std::chrono::steady_clock::now();
 lastBuildMilliseconds=lastRoofMilliseconds=lastFieldMilliseconds=lastUploadMilliseconds=0;
 for(double v:eye)if(!std::isfinite(v)||v<INT_MIN+128.0||v>INT_MAX-128.0)return false;
 GridPosition center{int(std::floor(eye[0]+.5)),int(std::floor(eye[1]+.5)),int(std::floor(eye[2]+.5))};
 GridPosition anchor{int(std::floor(eye[0]/4))*4,int(std::floor(eye[1]/4))*4,int(std::floor(eye[2]/4))*4};
 GridPosition minimum=held?GridPosition{center.x-16,center.y-16,center.z-16}:GridPosition{anchor.x-16,anchor.y-16,anchor.z-16};
 const std::optional<GridPosition> hand=held?std::optional<GridPosition>{center}:std::nullopt;
 if(!std::isfinite(activeSeconds)||activeSeconds<0)return false;
 transitionSeconds=std::min(.15,transitionSeconds+activeSeconds);
 const bool teleport=ready&&(std::abs(static_cast<long long>(minimum.x)-lastMinimum.x)>8||std::abs(static_cast<long long>(minimum.y)-lastMinimum.y)>8||std::abs(static_cast<long long>(minimum.z)-lastMinimum.z)>8);
 const bool cancelHistory=fieldDirty||columnsDirty||teleport;
 if(cancelHistory){transitionSeconds=.15;r.previousLightTexture=0;}
 // Queue rapid ordinary anchor changes until the previous sky presentation settles.
 // RGB can still rebuild at every held-source cell inside this retained anchor.
 if(!held&&ready&&!cancelHistory&&transitionSeconds<.15)minimum=lastMinimum;
 r.skyTransition=float(transitionSeconds/.15);
 const bool moved=!ready||!samePosition(lastMinimum,minimum);
 const bool changedHand=hand.has_value()!=lastHeld.has_value()||(hand&&lastHeld&&!samePosition(*hand,*lastHeld));
 if(!dirty&&!moved&&!changedHand&&!fieldDirty&&!columnsDirty)return true;
 const auto roofRead=[&](int x,int z){return highest(source,world,x,z);};
 const SkyRead sky=roofRead;
 // Retain exactly the chunks intersecting this build. A 33-cell axis spans
 // at most three chunks; evicting a map endpoint during reads can evict the
 // current negative-coordinate chunk thousands of times in one rebuild.
 const auto firstChunk=splitBlockPosition(minimum).chunk;
 const auto lastChunk=splitBlockPosition({minimum.x+LightSide-1,minimum.y+LightSide-1,minimum.z+LightSide-1}).chunk;
 for(auto it=cellChunks.begin();it!=cellChunks.end();){const auto& k=it->first;
  if(k[0]<firstChunk.x||k[0]>lastChunk.x||k[1]<firstChunk.y||k[1]>lastChunk.y||k[2]<firstChunk.z||k[2]>lastChunk.z)it=cellChunks.erase(it);else ++it;
 }
 // Resolve each source chunk once per build. Addresses stay valid in the
 // ordered cache until the next field is prepared.
 std::array<const Chunk*,27> lookup{};
 std::array<bool,27> resolved{};
 lastSourceMilliseconds=0;lastNativeHits=0;
 // On cold geology stacks, evaluate height, soil and cave planes once per
 // column. Stored edits and existing native chunks always take priority.
 if(source&&isGeologicalTerrain(source->settings.profile)&&firstChunk.y>=-16&&lastChunk.y<=15){
  const auto start=std::chrono::steady_clock::now();
  for(int z=firstChunk.z;z<=lastChunk.z;++z)for(int x=firstChunk.x;x<=lastChunk.x;++x){
   bool cold=true;
   for(int y=firstChunk.y;y<=lastChunk.y;++y){
    const ChunkKey key{x,y,z};
    const auto region=splitChunkPosition({x,y,z}).region;
    const RegionKey id{region.x,region.y,region.z};
    if(cellChunks.contains(key)||source->active.regions.contains(id)||source->inactive.contains(id)||
       (r.volumeSource==source&&r.volumeCachingEnabled&&r.volumeCpuCache.chunks.contains(key))){
     cold=false;break;
    }
   }
   if(!cold)continue;
   std::array<Chunk,3> stack;
   std::array<BlockType,48> line;
   for(int dz=0;dz<16;++dz)for(int dx=0;dx<16;++dx){
    if(!sampleTerrainRange(source->settings,x*16+dx,z*16+dz,firstChunk.y*16,line))return false;
    for(int i=0;i<48;++i)stack[i/16].blocks[dx+16*(dz+16*(i%16))]=line[i];
   }
   for(int i=0;i<3;++i)cellChunks.emplace(ChunkKey{x,firstChunk.y+i,z},std::move(stack[i]));
   sourceChunkReads+=3;
  }
  lastSourceMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 }
 const auto batchMilliseconds=lastSourceMilliseconds;
 const LightRead read=[&](GridPosition p)->BlockQuery{
  const auto supported=[&](BlockQuery q){
   if(!isTorch(q.type))return q;
   const auto d=torchSupport(q.type);const long long x=static_cast<long long>(p.x)+d.x,y=static_cast<long long>(p.y)+d.y,z=static_cast<long long>(p.z)+d.z;
   if(x<INT_MIN||x>INT_MAX||y<INT_MIN||y>INT_MAX||z<INT_MIN||z>INT_MAX){q.type=BlockType::Air;
   return q;}
   auto support=queryBlock(world,int(x),int(y),int(z));
   if(support.status!=BlockQueryStatus::Available&&source){int height=0;if(sampleTerrainHeight(source->settings,int(x),int(z),height))support={BlockQueryStatus::Available,readTerrainVisualCell(*source,{int(x),int(y),int(z)},height)};}
   if(support.status!=BlockQueryStatus::Available||!isOpaqueFullCube(support.type))q.type=BlockType::Air;
   return q;
  };
  if(!source)return supported(queryBlock(world,p.x,p.y,p.z));
  const auto a=splitBlockPosition(p);const ChunkKey key{a.chunk.x,a.chunk.y,a.chunk.z};
  const int slot=a.chunk.x-firstChunk.x+3*(a.chunk.y-firstChunk.y+3*(a.chunk.z-firstChunk.z));
  if(!resolved[slot]){
   resolved[slot]=true;
   auto it=cellChunks.find(key);
   if(it==cellChunks.end()){
    Chunk next;
    auto native=r.volumeCpuCache.chunks.find(key);
    if(r.volumeSource==source&&r.volumeCachingEnabled&&native!=r.volumeCpuCache.chunks.end()){
     next=native->second;++lastNativeHits;
    }else{
     ++sourceChunkReads;
     const auto start=std::chrono::steady_clock::now();
     bool ok=readTerrainVisualChunk(*source,a.chunk,next);
     lastSourceMilliseconds+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
     if(!ok)return {};
    }
    it=cellChunks.emplace(key,std::move(next)).first;
   }
   lookup[slot]=&it->second;
  }
  if(!lookup[slot])return {};
  const auto l=a.local;
  return supported({BlockQueryStatus::Available,lookup[slot]->blocks[l.x+16*(l.z+16*l.y)]});
 };
 const auto fieldStart=std::chrono::steady_clock::now();
 auto field=buildLightVolume(minimum,read,sky,hand);propagationSteps=field.propagationSteps;
 skylight.publish(field);
 lastFieldMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-fieldStart).count()-lastRoofMilliseconds+batchMilliseconds;
 auto uploadStart=std::chrono::steady_clock::now();
 if(!uploadSkylight(r,center))return false;
 if(moved&&ready&&!cancelHistory&&transitionSeconds>=.15){
  std::swap(volumeTexture,previousTexture);std::swap(volumeAllocated,previousAllocated);
  r.previousLightTexture=previousTexture;r.previousLightMinimum=r.localLightMinimum;
  transitionSeconds=0;r.skyTransition=0;
 }
 if(!volumeTexture)glGenTextures(1,&volumeTexture);
 if(!roofTexture)glGenTextures(1,&roofTexture);
 glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,volumeTexture);parameters(GL_TEXTURE_3D);
 glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 // Reserve bit 4 of sky for occupancy; the four 0..15 light channels stay intact.
 for(std::size_t i=0;i<field.cells.size();++i)if(field.blocked[i])field.cells[i][0]|=16;
 if(!volumeAllocated){glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,LightSide,LightSide,LightSide,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);volumeAllocated=true;}glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,LightSide,LightSide,LightSide,GL_RGBA,GL_UNSIGNED_BYTE,field.cells.data());
 lastUploadMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-uploadStart).count();
 const auto roofAnchor=workAnchor.value_or(anchor);
 GridPosition roofMinimum{roofAnchor.x-RoofSide/2,0,roofAnchor.z-RoofSide/2};
 if(!deferRoof&&(dirty||columnsDirty||!ready||roofMinimum.x!=lastRoofMinimum.x||roofMinimum.z!=lastRoofMinimum.z)){
  std::vector<float> data(RoofSide*RoofSide);publishedRoofs.resize(RoofSide*RoofSide);
  for(int z=0;z<RoofSide;++z)for(int x=0;x<RoofSide;++x){
   const auto roof=roofRead(roofMinimum.x+x,roofMinimum.z+z);
   publishedRoofs[x+RoofSide*z]=roof;data[x+RoofSide*z]=float(worldToRenderPoint({0.,double(roof),0.})[1]);
  }
  uploadStart=std::chrono::steady_clock::now();
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,roofTexture);parameters(GL_TEXTURE_2D);
  if(!roofAllocated){glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,RoofSide,RoofSide,0,GL_RED,GL_FLOAT,nullptr);roofAllocated=true;}glTexSubImage2D(GL_TEXTURE_2D,0,0,0,RoofSide,RoofSide,GL_RED,GL_FLOAT,data.data());lastRoofMinimum=roofMinimum;roofPublicationNeeded=false;roofReady=true;roofCoverageRetained=true;
  lastUploadMilliseconds+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-uploadStart).count();
 }
 // Evict only columns outside the current visibility footprint.
 for(auto it=roofs.begin();!deferRoof&&it!=roofs.end();){auto k=it->first;
  if(k[0]<roofMinimum.x||k[0]>=roofMinimum.x+RoofSide||k[1]<roofMinimum.z||k[1]>=roofMinimum.z+RoofSide)it=roofs.erase(it);else ++it;
 }
 const auto min=worldToRenderPoint({double(minimum.x),double(minimum.y),double(minimum.z)});
 const auto rm=worldToRenderPoint({double(roofMinimum.x),0.,double(roofMinimum.z)});
 r.localLightTexture=volumeTexture;r.skyRoofTexture=roofTexture;r.localLightMinimum={float(min[0]),float(min[1]),float(min[2])};if(!deferRoof)r.skyRoofMinimum={float(rm[0]),float(rm[2])};
 editedRoofs.clear();r.occlusionReady=true;fieldDirty=false;columnsDirty=false;lastMinimum=minimum;lastHeld=hand;ready=true;conservativeNeeded=false;++rebuilds;
 lastBuildMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
 glActiveTexture(GL_TEXTURE0);return glGetError()==GL_NO_ERROR;
}
bool LocalLighting::conservative(RendererState& r,GridPosition anchor,bool full){
 if(!volumeTexture)glGenTextures(1,&volumeTexture);
 if(!roofTexture)glGenTextures(1,&roofTexture);
 std::vector<LightPixel> dark(LightCellCount);
 glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,volumeTexture);parameters(GL_TEXTURE_3D);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 if(!volumeAllocated){glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,LightSide,LightSide,LightSide,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);volumeAllocated=true;}glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,LightSide,LightSide,LightSide,GL_RGBA,GL_UNSIGNED_BYTE,dark.data());
 glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,roofTexture);parameters(GL_TEXTURE_2D);
 if(full){roofReady=false;roofCoverageRetained=false;std::vector<float> roof(RoofSide*RoofSide,float(INT_MAX));if(!roofAllocated){glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,RoofSide,RoofSide,0,GL_RED,GL_FLOAT,nullptr);roofAllocated=true;}glTexSubImage2D(GL_TEXTURE_2D,0,0,0,RoofSide,RoofSide,GL_RED,GL_FLOAT,roof.data());}
 else for(auto p:editedRoofs){const auto x=static_cast<long long>(p[0])-lastRoofMinimum.x,z=static_cast<long long>(p[1])-lastRoofMinimum.z;const float unknown=float(INT_MAX);if(x>=0&&x<RoofSide&&z>=0&&z<RoofSide){roofReady=false;glTexSubImage2D(GL_TEXTURE_2D,0,int(x),int(z),1,1,GL_RED,GL_FLOAT,&unknown);}}
 const auto m=worldToRenderPoint({double(anchor.x-16),double(anchor.y-16),double(anchor.z-16)});
 const auto rm=worldToRenderPoint({double(anchor.x-RoofSide/2),0,double(anchor.z-RoofSide/2)});
 r.localLightTexture=volumeTexture;r.skyRoofTexture=roofTexture;r.localLightMinimum={float(m[0]),float(m[1]),float(m[2])};if(full)r.skyRoofMinimum={float(rm[0]),float(rm[2])};
 if(!uploadSkylight(r,anchor))return false;
 editedRoofs.clear();r.occlusionReady=true;r.previousLightTexture=0;r.skyTransition=1;transitionSeconds=.15;ready=false;conservativeNeeded=false;glActiveTexture(GL_TEXTURE0);return glGetError()==GL_NO_ERROR;
}
bool LocalLighting::updateBounded(RendererState& r,const World& world,const TerrainRegionSet* source,std::array<double,3> eye,bool held,bool dirty,double activeSeconds,std::size_t budget,double milliseconds){
 const auto begin=std::chrono::steady_clock::now();
 completionSeconds=0;
 lastBuildMilliseconds=lastRoofMilliseconds=lastFieldMilliseconds=lastUploadMilliseconds=0;
 if(!budget||budget>RoofSide*RoofSide||!std::isfinite(milliseconds)||milliseconds<0||!std::isfinite(activeSeconds)||activeSeconds<0)return false;
 for(double v:eye)if(!std::isfinite(v)||v<INT_MIN+128.0||v>INT_MAX-128.0)return false;
 GridPosition anchor{int(std::floor(eye[0]/4))*4,int(std::floor(eye[1]/4))*4,int(std::floor(eye[2]/4))*4};
 // A moving candidate retains unfinished overlapping coordinates. New strips
 // append behind them, so ordinary four-cell shifts cannot restart acquisition.
 const bool jump=requestedAnchor&&(std::abs(static_cast<long long>(anchor.x)-requestedAnchor->x)>8||std::abs(static_cast<long long>(anchor.z)-requestedAnchor->z)>8);
 requestedAnchor=anchor;
 if(jump){conservativeNeeded=true;workAnchor.reset();localAnchor.reset();}
 if(!workAnchor||workAnchor->x!=anchor.x||workAnchor->z!=anchor.z){
  const int x0=anchor.x-RoofSide/2,z0=anchor.z-RoofSide/2;
  std::vector<std::array<int,2>> next;next.reserve(RoofSide*RoofSide);
  if(workAnchor)for(std::size_t i=roofCursor;i<roofQueue.size();++i){auto p=roofQueue[i];if(p[0]>=x0&&p[0]<x0+RoofSide&&p[1]>=z0&&p[1]<z0+RoofSide)next.push_back(p);}
  for(int z=z0;z<z0+RoofSide;++z)for(int x=x0;x<x0+RoofSide;++x){
   if(workAnchor&&x>=workAnchor->x-RoofSide/2&&x<=workAnchor->x+RoofSide/2&&z>=workAnchor->z-RoofSide/2&&z<=workAnchor->z+RoofSide/2)continue;
   next.push_back({x,z});
  }
  if(!workAnchor){workSeconds=0;workFrames=0;workStarted=begin;}
  else if(roofCursor==roofQueue.size()){workSeconds=0;workFrames=0;workStarted=begin;}
  roofQueue=std::move(next);roofCursor=0;workAnchor=anchor;
 }
 if(!localAnchor||!samePosition(*localAnchor,anchor)){localAnchor=anchor;localCursor=0;}
 ++workFrames;workSeconds+=activeSeconds;
 if((conservativeNeeded||!editedRoofs.empty())&&!conservative(r,anchor,conservativeNeeded))return false;
 const auto reads=columnReads;const auto acquisition=std::chrono::steady_clock::now();
 const auto exhausted=[&]{return columnReads-reads>=budget||(milliseconds>0&&std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-acquisition).count()>=milliseconds);};
 while(localCursor<LightSide*LightSide){
  if(exhausted())break;
  highest(source,world,anchor.x-LightSide/2+int(localCursor%LightSide),anchor.z-LightSide/2+int(localCursor/LightSide));++localCursor;
 }
 while(roofCursor<roofQueue.size()){
  if(exhausted())break;
  const auto p=roofQueue[roofCursor++];highest(source,world,p[0],p[1]);
 }
 pendingColumns=roofQueue.size()-roofCursor+(LightSide*LightSide-localCursor);const double roofMs=lastRoofMilliseconds;
 if(localCursor==LightSide*LightSide){
  deferRoof=roofCursor<roofQueue.size();
  const bool publish=!deferRoof&&(lastRoofMinimum.x!=workAnchor->x-RoofSide/2||lastRoofMinimum.z!=workAnchor->z-RoofSide/2||columnsDirty||!ready||roofPublicationNeeded);
  const bool ok=update(r,world,source,eye,held,dirty||publish,activeSeconds);deferRoof=false;if(!ok)return false;
  lastRoofMilliseconds+=roofMs;
  if(publish)completionSeconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-workStarted).count();
 }
 lastBuildMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();return true;
}
void LocalLighting::invalidateWorker(bool all){
 solvedSection.reset();++contentRevision;roofSnapshot.reset();snapshotKeys.clear();snapshotCursor=0;workerReset|=all;
 if(roofWorker)roofWorker->cancel(contentRevision);
}
bool LocalLighting::updateAsync(RendererState& r,const World& world,const TerrainRegionSet* source,std::array<double,3> eye,bool held,bool dirty,double activeSeconds,std::size_t regionBudget,double milliseconds){
 const auto begin=std::chrono::steady_clock::now();completionSeconds=0;lastSnapshotMilliseconds=lastWorkerMilliseconds=lastSourceMilliseconds=0;lastNativeHits=0;lastSnapshotRegions=0;
 lastBuildMilliseconds=lastRoofMilliseconds=lastFieldMilliseconds=lastUploadMilliseconds=0;
 if(!regionBudget||regionBudget>64||!std::isfinite(milliseconds)||milliseconds<0||!std::isfinite(activeSeconds)||activeSeconds<0)return false;
 for(double v:eye)if(!std::isfinite(v)||v<INT_MIN+128.0||v>INT_MAX-128.0)return false;
 const TerrainSettings settings=source?source->settings:TerrainSettings{};
 if(workerProcedural&&(*workerProcedural!=(source!=nullptr)||workerSettings->seed!=settings.seed||workerSettings->profile!=settings.profile||workerSettings->minimumSurfaceY!=settings.minimumSurfaceY||workerSettings->maximumSurfaceY!=settings.maximumSurfaceY)){invalidateAll();workerSeeded=false;}
 workerSettings=settings;workerProcedural=source!=nullptr;
 const GridPosition anchor{int(std::floor(eye[0]/4))*4,int(std::floor(eye[1]/4))*4,int(std::floor(eye[2]/4))*4};
 const bool movedXZ=!requestedAnchor||anchor.x!=requestedAnchor->x||anchor.z!=requestedAnchor->z;
 const bool jump=requestedAnchor&&(std::abs(static_cast<long long>(anchor.x)-requestedAnchor->x)>8||std::abs(static_cast<long long>(anchor.z)-requestedAnchor->z)>8);
 // A horizontal jump invalidates the request, not the world-space roof
 // samples that still overlap the next view. Keep the old texture at its origin.
 if(jump){invalidateWorker(false);conservativeNeeded|=!roofCoverageRetained;}
 requestedAnchor=anchor;
 if(!roofWorker){roofWorker=std::make_unique<RoofWorker>();roofWorker->cancel(contentRevision);}
 if((conservativeNeeded||!editedRoofs.empty())&&!conservative(r,anchor,conservativeNeeded))return false;
 if(auto result=roofWorker->poll()){
  ++workerJobs;workerReads+=result->reads;workerCacheColumns=result->cacheColumns;lastWorkerMilliseconds=result->milliseconds;
  if(result->failed)return false;
  if(result->cancelled)++cancelledJobs;
  else if(result->revision!=contentRevision||std::abs(eye[0]-result->anchor.x)>8||std::abs(eye[2]-result->anchor.z)>8)++staleJobs;
  else{
   std::vector<float> data(result->heights.size());for(std::size_t i=0;i<data.size();++i)data[i]=float(worldToRenderPoint({0.,double(result->heights[i]),0.})[1]);
   const auto upload=std::chrono::steady_clock::now();glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,roofTexture);parameters(GL_TEXTURE_2D);
   if(!roofAllocated){glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,RoofSide,RoofSide,0,GL_RED,GL_FLOAT,nullptr);roofAllocated=true;}glTexSubImage2D(GL_TEXTURE_2D,0,0,0,RoofSide,RoofSide,GL_RED,GL_FLOAT,data.data());lastUploadMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-upload).count();
   lastRoofMinimum={result->anchor.x-RoofSide/2,0,result->anchor.z-RoofSide/2};const auto min=worldToRenderPoint({double(lastRoofMinimum.x),0.,double(lastRoofMinimum.z)});
   r.skyRoofMinimum={float(min[0]),float(min[2])};publishedRoofs=std::move(result->heights);roofReady=true;roofCoverageRetained=true;roofPublicationNeeded=false;
   if(result->section&&skylight.publishSection(*result->section)){
    solvedSection=result->section->key;
    const auto pageStart=std::chrono::steady_clock::now();
    if(!uploadSkylight(r,anchor))return false;
    lastUploadMilliseconds+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-pageStart).count();
   }
   completionSeconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-asyncStarted).count();glActiveTexture(GL_TEXTURE0);
  }
 }
 // Readiness certifies the actual eye's 96-cell plant footprint, rather than
 // only the quantized four-cell request anchor. Retention is reported separately.
 roofReady=roofCoverageRetained&&!roofPublicationNeeded&&std::abs(eye[0]-lastRoofMinimum.x-RoofSide/2)<=8&&std::abs(eye[2]-lastRoofMinimum.z-RoofSide/2)<=8;
 const auto prep=std::chrono::steady_clock::now();
 const auto c=splitBlockPosition(anchor).chunk;
 const ChunkKey pageKey{c.x,c.y,c.z};
 const bool missingPage=source&&hasSignedTerrain(settings.profile)&&c.y>=-16&&c.y<=16&&
     (solvedSection!=pageKey||!skylight.pages.contains(pageKey));
 const bool roofNeeded=missingPage||!roofReady||roofPublicationNeeded||lastRoofMinimum.x!=anchor.x-RoofSide/2||lastRoofMinimum.z!=anchor.z-RoofSide/2;
 if(!roofWorker->outstanding()&&!roofSnapshot&&roofNeeded){
  roofSnapshot=std::make_shared<TerrainRegionSet>(source?source->settings:TerrainSettings{});roofSnapshot->active.minimumY=world.minimumY;roofSnapshot->active.maximumY=world.maximumY;
  snapshotKeys.clear();snapshotCursor=0;snapshotAnchor=anchor;asyncStarted=prep;
  const int x0=anchor.x-RoofSide/2,z0=anchor.z-RoofSide/2;
  const auto consider=[&](const auto& regions){for(const auto& [key,region]:regions){(void)region;const long long x=static_cast<long long>(key[0])*32,z=static_cast<long long>(key[2])*32;if(x+31>=x0&&x<x0+RoofSide&&z+31>=z0&&z<z0+RoofSide)snapshotKeys.push_back(key);}};
  consider(world.regions);if(source)consider(source->inactive);
 }
 if(roofSnapshot){
  std::size_t copied=0;
  while(snapshotCursor<snapshotKeys.size()&&copied<regionBudget){
   if(copied&&milliseconds>0&&std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-prep).count()>=milliseconds)break;
   const auto key=snapshotKeys[snapshotCursor++];auto found=world.regions.find(key);
   if(found!=world.regions.end())roofSnapshot->active.regions.emplace(key,found->second);
   else if(source){auto inactive=source->inactive.find(key);if(inactive!=source->inactive.end())roofSnapshot->active.regions.emplace(key,inactive->second);}
   ++copied;
  }
  lastSnapshotRegions=copied;
  snapshotBytes=roofSnapshot->active.regions.size()*sizeof(Region)+snapshotKeys.size()*sizeof(RegionKey);
  if(snapshotCursor==snapshotKeys.size()){
   RoofRequest request;request.anchor=snapshotAnchor;request.revision=contentRevision;request.snapshot=roofSnapshot;request.procedural=source!=nullptr;request.solveSection=missingPage;request.reset=workerReset;request.edits=workerEdits;
   if(!workerSeeded&&roofCoverageRetained){snapshotBytes+=publishedRoofs.size()*sizeof(int);request.seed=publishedRoofs;request.seedMinimum=lastRoofMinimum;}
   if(!roofWorker->submit(std::move(request)))return false;
   workerSeeded=true;workerReset=false;workerEdits.clear();roofSnapshot.reset();snapshotKeys.clear();
  }
 }
 lastSnapshotMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-prep).count();
 // Keep current-hand RGB and the exact 33^3 field synchronous. Roof worker
 // latency can never publish an obsolete held-source position.
 const double upload=lastUploadMilliseconds;
 workAnchor.reset();deferRoof=true;const bool ok=update(r,world,source,eye,held,dirty,activeSeconds);deferRoof=false;
 lastUploadMilliseconds+=upload;
 if(movedXZ){for(auto it=roofs.begin();it!=roofs.end();)if(it->first[0]<anchor.x-RoofSide/2||it->first[0]>anchor.x+RoofSide/2||it->first[1]<anchor.z-RoofSide/2||it->first[1]>anchor.z+RoofSide/2)it=roofs.erase(it);else ++it;}
 pendingColumns=roofSnapshot?RoofSide*RoofSide:roofWorker->remaining();asyncPending=(roofSnapshot?1:0)+roofWorker->outstanding();
 lastBuildMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
 return ok&&glGetError()==GL_NO_ERROR;
}
void LocalLighting::release(){glDeleteTextures(1,&skyPages);glDeleteTextures(1,&skyIndex);skyPages=skyIndex=0;skyEyeChunk.reset();skyMapping=UINT64_MAX;skylight.clear();invalidateWorker(true);roofWorker.reset();workerSeeded=false;workerSettings.reset();workerProcedural.reset();workerEdits.clear();publishedRoofs.clear();glDeleteTextures(1,&volumeTexture);glDeleteTextures(1,&previousTexture);glDeleteTextures(1,&roofTexture);volumeTexture=previousTexture=roofTexture=0;volumeAllocated=previousAllocated=roofAllocated=false;transitionSeconds=.15;roofs.clear();cellChunks.clear();ready=false;workAnchor.reset();localAnchor.reset();requestedAnchor.reset();roofQueue.clear();roofReady=false;roofCoverageRetained=false;pendingColumns=0;asyncPending=0;conservativeNeeded=true;roofPublicationNeeded=true;editedRoofs.clear();}
