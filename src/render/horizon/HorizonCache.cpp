// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "HorizonCache.hpp"
#include <algorithm>
#include <cmath>
#include <new>
#include <tuple>
#include <limits>
#include <chrono>
namespace {
bool sameSettings(const TerrainSettings& a,const TerrainSettings& b){return a.seed==b.seed&&a.profile==b.profile&&a.minimumSurfaceY==b.minimumSurfaceY&&a.maximumSurfaceY==b.maximumSurfaceY;}
bool inside(const HorizonKey& key,int x,int z,int r){return std::abs(std::int64_t(key[0])-x)<=r&&std::abs(std::int64_t(key[1])-z)<=r;}
bool completeRing(const HorizonCache& c,int r){
 for(int z=-r;z<=r;++z)for(int x=-r;x<=r;++x){
  if(std::max(std::abs(x),std::abs(z))!=r)continue;
  if(!horizonTileReady(c,{c.centerX+x,c.centerZ+z}))return false;
 }
 return true;
}
void updateCoverage(HorizonCache& c){while(c.coverage<c.radius&&completeRing(c,c.coverage+1))++c.coverage;}
}
int surfaceHorizonStep(int ring,int retainedStep){
 if(ring<=8)return 1;
 if(retainedStep==1&&ring<=10)return 1;
 if(ring<=16)return 2;
 if(retainedStep==2&&ring<=18)return 2;
 return 4;
}
bool requestHorizon(HorizonCache& c,const TerrainSettings& settings,int x,int z,int radius) {
 constexpr int bound=std::numeric_limits<int>::max()/16-40;
 if(!validViewDistance(radius)||!validTerrainSettings(settings)||x < -bound||x>bound||z < -bound||z>bound)return false;
 if(c.exactVoxels)c.wantVolume=true;
 const bool changed=c.exactVoxels!=c.plannedExactVoxels||!c.initialized||!sameSettings(c.settings,settings)||c.wantVolume!=c.volumeMode;
 if(!changed&&x==c.centerX&&z==c.centerZ&&radius==c.radius&&c.editRevision==c.plannedEditRevision)return true;
 try {
  std::vector<HorizonRequest> queue;queue.reserve((2*radius+1)*(2*radius+1));
  for(int dz=-radius;dz<=radius;++dz)for(int dx=-radius;dx<=radius;++dx){
   const int ring=std::max(std::abs(dx),std::abs(dz));
   HorizonKey key{x+dx,z+dz};auto old=c.tiles.find(key);
   const int retained=!changed&&old!=c.tiles.end()?old->second.mesh.step:0;
   const int step=c.exactVoxels?1:c.wantVolume?4:surfaceHorizonStep(ring,retained);
   if(changed||old==c.tiles.end()||old->second.mesh.step!=step||c.dirty.contains(key))queue.push_back({key,step});
  }
  std::sort(queue.begin(),queue.end(),[&](auto a,auto b){
   auto rank=[&](auto k){int dx=k[0]-x,dz=k[1]-z;return std::tuple{std::max(std::abs(dx),std::abs(dz)),dx*dx+dz*dz,k};};
   return rank(a.key)<rank(b.key);
  });
  c.spareBytes=0;
  if(changed){c.tiles.clear();c.dirty.clear();}
  else for(auto it=c.tiles.begin();it!=c.tiles.end();){
   if(inside(it->first,x,z,radius)){++it;continue;}
   const auto bytes=it->second.uploadedBytes;
   if(c.exactVoxels && c.radius==radius && !c.dirty.contains(it->first) &&
      inside(it->first,x,z,radius+1) && bytes && bytes<=c.spareBudget-c.spareBytes){
    c.spareBytes+=bytes;
    ++it;
   }else it=c.tiles.erase(it);
  }
  for(auto it=c.dirty.begin();it!=c.dirty.end();)if(!inside(*it,x,z,radius))it=c.dirty.erase(it);else ++it;
  c.settings=settings;c.centerX=x;c.centerZ=z;c.radius=radius;c.coverage=-1;c.initialized=true;c.volumeMode=c.wantVolume;c.plannedExactVoxels=c.exactVoxels;
  c.queue.swap(queue);c.cursor=0;++c.revision;c.plannedEditRevision=c.editRevision;
  for(auto& [key,tile]:c.tiles)if(!c.dirty.contains(key)&&tile.mesh.ready&&tile.mesh.step==(c.exactVoxels?1:c.volumeMode?4:surfaceHorizonStep(int(std::max(std::abs(std::int64_t(key[0])-c.centerX),std::abs(std::int64_t(key[1])-c.centerZ))),tile.mesh.step))&&tile.mesh.volumetric==c.volumeMode)tile.preparedRevision=c.revision;
  updateCoverage(c);
  return true;
 }catch(const std::bad_alloc&){return false;}
}
HorizonProgress advanceHorizon(HorizonCache& c,std::size_t budget,double cpuBudgetMilliseconds) {
 if(!c.initialized||budget==0||budget>64||!std::isfinite(cpuBudgetMilliseconds)||cpuBudgetMilliseconds<0)return HorizonProgress::Failed;
 try {
  const auto start=std::chrono::steady_clock::now();
  for(std::size_t done=0;done<budget&&c.cursor<c.queue.size();++done){
   if(done&&cpuBudgetMilliseconds>0&&std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()>=cpuBudgetMilliseconds)break;
   const auto request=c.queue[c.cursor];auto mesh=c.exactVoxels?buildExactColumnMesh(c.settings,request.key[0],request.key[1],c.source):c.volumeMode?buildCaveHorizonMesh(c.settings,request.key[0],request.key[1],c.source):buildHorizonMesh(c.settings,request.key[0],request.key[1],request.step,c.source);
   if(!mesh.ready)return HorizonProgress::Failed;
   HorizonTile tile{std::move(mesh),++c.serial,c.revision};c.tiles.insert_or_assign(request.key,std::move(tile));c.dirty.erase(request.key);++c.cursor;
  }
  updateCoverage(c);return c.cursor==c.queue.size()?HorizonProgress::Ready:HorizonProgress::Pending;
 }catch(const std::bad_alloc&){return HorizonProgress::Failed;}
}
void invalidateHorizon(HorizonCache& c,const GridPosition& block){
 ++c.editRevision;
 const auto p=splitBlockPosition(block).chunk;
 for(auto offset:std::array<HorizonKey,5>{{{0,0},{1,0},{-1,0},{0,1},{0,-1}}})c.dirty.insert({p.x+offset[0],p.z+offset[1]});
 c.coverage=-1;if(c.initialized)updateCoverage(c);
}
std::size_t horizonPayloadBytes(const HorizonCache& c){
 std::size_t result=0;for(const auto& [key,tile]:c.tiles){(void)key;result+=tile.mesh.vertices.size()*sizeof(HorizonVertex)+tile.mesh.indices.size()*sizeof(std::uint32_t);}return result;
}

std::size_t horizonWorkBudget(const HorizonCache& c,bool foregroundBusy) {
 return !foregroundBusy && c.initialized && c.cursor<c.queue.size() && c.queue[c.cursor].step==4 ? 16u : 4u;
}

bool commitHorizonMesh(HorizonCache& c,HorizonRequest request,std::uint64_t revision,HorizonMesh mesh){
 if(!c.initialized||revision!=c.revision||c.cursor>=c.queue.size()||!mesh.ready||mesh.chunkX!=request.key[0]||mesh.chunkZ!=request.key[1]||mesh.step!=request.step||mesh.volumetric!=c.volumeMode||mesh.exactVoxels!=c.exactVoxels)return false;
 auto expected=c.queue[c.cursor];if(expected.key!=request.key||expected.step!=request.step)return false;
 try{c.tiles.insert_or_assign(request.key,HorizonTile{std::move(mesh),++c.serial,c.revision});c.dirty.erase(request.key);++c.cursor;updateCoverage(c);return true;}catch(const std::bad_alloc&){return false;}
}

bool commitAvailableHorizonMesh(HorizonCache& c,HorizonRequest request,std::uint64_t revision,HorizonMesh mesh){
 if(revision!=c.revision||!mesh.ready||mesh.chunkX!=request.key[0]||mesh.chunkZ!=request.key[1]||mesh.step!=request.step||mesh.volumetric!=c.volumeMode||mesh.exactVoxels!=c.exactVoxels)return false;
 auto begin=c.queue.begin()+std::ptrdiff_t(c.cursor);
 auto found=std::find_if(begin,c.queue.end(),[&](auto q){return q.key==request.key&&q.step==request.step;});
 if(found==c.queue.end())return false;
 std::rotate(begin,found,found+1);return commitHorizonMesh(c,request,revision,std::move(mesh));
}

int desiredHorizonStep(const HorizonCache& c,HorizonKey key){
 const auto ring=std::max(std::abs(std::int64_t(key[0])-c.centerX),std::abs(std::int64_t(key[1])-c.centerZ));
 auto old=c.tiles.find(key);return c.exactVoxels?1:c.volumeMode?4:surfaceHorizonStep(int(ring),old!=c.tiles.end()?old->second.mesh.step:0);
}
bool horizonTileReady(const HorizonCache& c,HorizonKey key,bool desiredLod){
 if(!c.initialized||c.dirty.contains(key))return false;
 auto found=c.tiles.find(key);if(found==c.tiles.end())return false;
 const auto& tile=found->second;const auto& mesh=tile.mesh;
 if(!mesh.ready||mesh.chunkX!=key[0]||mesh.chunkZ!=key[1]||mesh.volumetric!=c.volumeMode||mesh.exactVoxels!=c.exactVoxels)return false;
 return !desiredLod||(tile.preparedRevision==c.revision&&mesh.step==(c.exactVoxels?1:c.volumeMode?4:surfaceHorizonStep(int(std::max(std::abs(std::int64_t(key[0])-c.centerX),std::abs(std::int64_t(key[1])-c.centerZ))),mesh.step)));
}
