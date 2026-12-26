// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "LocalLighting.hpp"
#include "Renderer.hpp"
#include "SceneSpace.hpp"
#include <chrono>
#include <climits>
#include <cmath>
namespace {
BlockQuery lightingCell(const TerrainRegionSet* source,const World& world,GridPosition p,int height){
 auto q=queryBlock(world,p.x,p.y,p.z);if(q.status==BlockQueryStatus::Available)return q;
 if(source)return {BlockQueryStatus::Available,readTerrainVisualCell(*source,p,height)};
 return q;
}
void parameters(GLenum target){
 glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(target,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(target,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
}
int LocalLighting::highest(const TerrainRegionSet* source,const World& world,int x,int z){
 auto key=std::array{x,z};if(auto it=roofs.find(key);it!=roofs.end())return it->second;
 ++columnReads;
 struct RoofTimer{double& value;std::chrono::steady_clock::time_point begin=std::chrono::steady_clock::now();~RoofTimer(){value+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();}} timer{lastRoofMilliseconds};
 int height=-257,top=-257;
 if(source){if(!sampleTerrainHeight(source->settings,x,z,height))return INT_MAX;top=height;}
 const auto consider=[&](const auto& regions){for(const auto& [key,r]:regions){(void)key;
  const long long rx=static_cast<long long>(r.position.x)*32,rz=static_cast<long long>(r.position.z)*32;
  if(x>=rx&&x<rx+32&&z>=rz&&z<rz+32)top=std::max(top,r.position.y*32+31);
 }};
 consider(world.regions);if(source)consider(source->inactive);
 top=std::min(top,256);
 int roof=-257;
 for(int y=top;y>=-256;--y){
  auto q=lightingCell(source,world,{x,y,z},height);
  if(q.status!=BlockQueryStatus::Available){if(!source){roof=INT_MAX;break;}continue;}
  if(isOpaqueFullCube(q.type)){roof=y;break;}
 }
 roofs.emplace(key,roof);return roof;
}
bool LocalLighting::update(RendererState& r,const World& world,const TerrainRegionSet* source,std::array<double,3> eye,bool held,bool dirty,double activeSeconds){
 const auto begin=std::chrono::steady_clock::now();
 lastBuildMilliseconds=lastRoofMilliseconds=lastFieldMilliseconds=lastUploadMilliseconds=0;
 for(double v:eye)if(!std::isfinite(v)||v<INT_MIN+128.0||v>INT_MAX-128.0)return false;
 GridPosition center{int(std::floor(eye[0]+.5)),int(std::floor(eye[1]+.5)),int(std::floor(eye[2]+.5))};
 GridPosition anchor{int(std::floor(eye[0]/4))*4,int(std::floor(eye[1]/4))*4,int(std::floor(eye[2]/4))*4};
 GridPosition minimum{anchor.x-16,anchor.y-16,anchor.z-16};
 const std::optional<GridPosition> hand=held?std::optional<GridPosition>{center}:std::nullopt;
 if(!std::isfinite(activeSeconds)||activeSeconds<0)return false;
 transitionSeconds=std::min(.15,transitionSeconds+activeSeconds);
 const bool teleport=ready&&(std::abs(static_cast<long long>(minimum.x)-lastMinimum.x)>8||std::abs(static_cast<long long>(minimum.y)-lastMinimum.y)>8||std::abs(static_cast<long long>(minimum.z)-lastMinimum.z)>8);
 const bool cancelHistory=columnsDirty||teleport;
 if(cancelHistory)transitionSeconds=.15;
 // Queue rapid ordinary anchor changes until the previous sky presentation settles.
 // RGB can still rebuild at every held-source cell inside this retained anchor.
 if(ready&&!cancelHistory&&transitionSeconds<.15)minimum=lastMinimum;
 r.skyTransition=float(transitionSeconds/.15);
 const bool moved=!ready||!samePosition(lastMinimum,minimum);
 const bool changedHand=hand.has_value()!=lastHeld.has_value()||(hand&&lastHeld&&!samePosition(*hand,*lastHeld));
 if(!dirty&&!moved&&!changedHand&&!columnsDirty)return true;
 const auto roofRead=[&](int x,int z){return highest(source,world,x,z);};
 const SkyRead sky=roofRead;
 const LightRead read=[&](GridPosition p)->BlockQuery{
  if(!source)return queryBlock(world,p.x,p.y,p.z);
  const auto a=splitBlockPosition(p);const ChunkKey key{a.chunk.x,a.chunk.y,a.chunk.z};
  auto it=cellChunks.find(key);
  if(it==cellChunks.end()){
   Chunk next;if(!readTerrainVisualChunk(*source,a.chunk,next))return {};
   if(cellChunks.size()>=128)cellChunks.erase(cellChunks.begin());
   it=cellChunks.emplace(key,std::move(next)).first;
  }
  const auto l=a.local;
  return {BlockQueryStatus::Available,it->second.blocks[l.x+16*(l.z+16*l.y)]};
 };
 const auto fieldStart=std::chrono::steady_clock::now();
 auto field=buildLightVolume(minimum,read,sky,hand);propagationSteps=field.propagationSteps;
 lastFieldMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-fieldStart).count()-lastRoofMilliseconds;
 auto uploadStart=std::chrono::steady_clock::now();
 if(moved&&ready&&!cancelHistory){
  std::swap(volumeTexture,previousTexture);
  r.previousLightTexture=previousTexture;r.previousLightMinimum=r.localLightMinimum;
  transitionSeconds=0;r.skyTransition=0;
 }
 if(!volumeTexture)glGenTextures(1,&volumeTexture);
 if(!roofTexture)glGenTextures(1,&roofTexture);
 glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,volumeTexture);parameters(GL_TEXTURE_3D);
 glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 // Reserve bit 4 of sky for occupancy; the four 0..15 light channels stay intact.
 for(std::size_t i=0;i<field.cells.size();++i)if(field.blocked[i])field.cells[i][0]|=16;
 glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,LightSide,LightSide,LightSide,0,GL_RGBA,GL_UNSIGNED_BYTE,field.cells.data());
 lastUploadMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-uploadStart).count();
 const auto roofAnchor=workAnchor.value_or(anchor);
 GridPosition roofMinimum{roofAnchor.x-RoofSide/2,0,roofAnchor.z-RoofSide/2};
 if(!deferRoof&&(dirty||columnsDirty||!ready||roofMinimum.x!=lastRoofMinimum.x||roofMinimum.z!=lastRoofMinimum.z)){
  std::vector<float> data(RoofSide*RoofSide);
  for(int z=0;z<RoofSide;++z)for(int x=0;x<RoofSide;++x){
   const auto roof=roofRead(roofMinimum.x+x,roofMinimum.z+z);
   data[x+RoofSide*z]=float(worldToRenderPoint({0.,double(roof),0.})[1]);
  }
  uploadStart=std::chrono::steady_clock::now();
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,roofTexture);parameters(GL_TEXTURE_2D);
  glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,RoofSide,RoofSide,0,GL_RED,GL_FLOAT,data.data());lastRoofMinimum=roofMinimum;roofPublicationNeeded=false;roofReady=true;
  lastUploadMilliseconds+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-uploadStart).count();
 }
 // Evict only columns outside the current visibility footprint.
 for(auto it=roofs.begin();!deferRoof&&it!=roofs.end();){auto k=it->first;
  if(k[0]<roofMinimum.x||k[0]>=roofMinimum.x+RoofSide||k[1]<roofMinimum.z||k[1]>=roofMinimum.z+RoofSide)it=roofs.erase(it);else ++it;
 }
 const auto min=worldToRenderPoint({double(minimum.x),double(minimum.y),double(minimum.z)});
 const auto rm=worldToRenderPoint({double(roofMinimum.x),0.,double(roofMinimum.z)});
 r.localLightTexture=volumeTexture;r.skyRoofTexture=roofTexture;r.localLightMinimum={float(min[0]),float(min[1]),float(min[2])};if(!deferRoof)r.skyRoofMinimum={float(rm[0]),float(rm[2])};
 editedRoofs.clear();r.occlusionReady=true;columnsDirty=false;lastMinimum=minimum;lastHeld=hand;ready=true;++rebuilds;
 lastBuildMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
 glActiveTexture(GL_TEXTURE0);return glGetError()==GL_NO_ERROR;
}
bool LocalLighting::conservative(RendererState& r,GridPosition anchor,bool full){
 if(!volumeTexture)glGenTextures(1,&volumeTexture);
 if(!roofTexture)glGenTextures(1,&roofTexture);
 std::vector<LightPixel> dark(LightCellCount);
 glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,volumeTexture);parameters(GL_TEXTURE_3D);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,LightSide,LightSide,LightSide,0,GL_RGBA,GL_UNSIGNED_BYTE,dark.data());
 glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,roofTexture);parameters(GL_TEXTURE_2D);
 if(full){roofReady=false;std::vector<float> roof(RoofSide*RoofSide,float(INT_MAX));glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,RoofSide,RoofSide,0,GL_RED,GL_FLOAT,roof.data());}
 else for(auto p:editedRoofs){const auto x=static_cast<long long>(p[0])-lastRoofMinimum.x,z=static_cast<long long>(p[1])-lastRoofMinimum.z;const float unknown=float(INT_MAX);if(x>=0&&x<RoofSide&&z>=0&&z<RoofSide)glTexSubImage2D(GL_TEXTURE_2D,0,int(x),int(z),1,1,GL_RED,GL_FLOAT,&unknown);}
 const auto m=worldToRenderPoint({double(anchor.x-16),double(anchor.y-16),double(anchor.z-16)});
 const auto rm=worldToRenderPoint({double(anchor.x-RoofSide/2),0,double(anchor.z-RoofSide/2)});
 r.localLightTexture=volumeTexture;r.skyRoofTexture=roofTexture;r.localLightMinimum={float(m[0]),float(m[1]),float(m[2])};if(full)r.skyRoofMinimum={float(rm[0]),float(rm[2])};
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
 const bool jump=requestedAnchor&&(std::abs(static_cast<long long>(anchor.x)-requestedAnchor->x)>8||std::abs(static_cast<long long>(anchor.y)-requestedAnchor->y)>8||std::abs(static_cast<long long>(anchor.z)-requestedAnchor->z)>8);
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
void LocalLighting::release(){glDeleteTextures(1,&volumeTexture);glDeleteTextures(1,&previousTexture);glDeleteTextures(1,&roofTexture);volumeTexture=previousTexture=roofTexture=0;transitionSeconds=.15;roofs.clear();cellChunks.clear();ready=false;workAnchor.reset();localAnchor.reset();requestedAnchor.reset();roofQueue.clear();roofReady=false;pendingColumns=0;conservativeNeeded=true;roofPublicationNeeded=true;editedRoofs.clear();}
