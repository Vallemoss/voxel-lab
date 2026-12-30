// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "render/horizon/HorizonCoverage.hpp"
template<class Lookup,class NativeOwner> HorizonCoverageState referenceCoverage(const HorizonCache& cache,Lookup&& lookup,NativeOwner&& nativeOwner){
 HorizonCoverageState state;if(!cache.initialized)return state;
 state.requested=cache.radius;state.prepared=cache.coverage;
 auto complete=[&](int radius,bool desired){
  for(int z=-radius;z<=radius;++z)for(int x=-radius;x<=radius;++x){
   if(std::max(std::abs(x),std::abs(z))!=radius)continue;
   HorizonKey key{cache.centerX+x,cache.centerZ+z};
   if(nativeOwner(key))continue;
   if(!horizonTileReady(cache,key,desired))return false;
   auto stamp=lookup(key);if(!stamp||!stamp->resident)return false;
   const auto& tile=cache.tiles.at(key);
   if(stamp->serial!=tile.serial||stamp->step!=tile.mesh.step||stamp->volumetric!=tile.mesh.volumetric)return false;
  }
  return true;
 };
 while(state.presented<cache.radius&&complete(state.presented+1,true))++state.presented;
 while(state.fallback<cache.radius&&complete(state.fallback+1,false))++state.fallback;
 return state;
}


#include "render/horizon/HorizonCoverage.hpp"

#include "TestHarness.hpp"
#include <cassert>
namespace {int coveragePass(){
 for(int radius:{12,16,24,32})for(int mode=0;mode<7;++mode){
  HorizonCache c;assert(requestHorizon(c,TerrainSettings{1337,0,0},-1,-1,radius));c.coverage=radius;
  std::map<HorizonKey,HorizonUploadStamp> uploads;
  for(auto q:c.queue){HorizonMesh mesh;mesh.ready=true;mesh.chunkX=q.key[0];mesh.chunkZ=q.key[1];mesh.step=q.step;
   c.tiles[q.key]={mesh,++c.serial,c.revision};uploads[q.key]={c.serial,q.step,false,true};}
  HorizonKey target{-1+radius,-1};std::set<HorizonKey> native;
  if(mode==1)uploads.erase(target);
  if(mode==2)c.dirty.insert(target);
  if(mode==3)++uploads[target].serial;
  if(mode==4){c.tiles[target].mesh.step=4;uploads[target].step=4;}
  if(mode==5)uploads[target].resident=false;
  if(mode==6){c.dirty.insert(target);native.insert(target);}
  std::size_t reads=0;auto lookup=[&](HorizonKey key)->std::optional<HorizonUploadStamp>{++reads;auto i=uploads.find(key);if(i==uploads.end())return {};return i->second;};
  auto own=[&](HorizonKey key){return native.contains(key);};
  auto expected=referenceCoverage(c,lookup,own);reads=0;auto actual=inspectHorizonCoverage(c,lookup,own);
  assert(actual.requested==expected.requested&&actual.prepared==expected.prepared&&actual.presented==expected.presented&&actual.fallback==expected.fallback);
  if(mode==0)assert(reads==std::size_t((2*radius+1)*(2*radius+1)));
 }
 return 0;
}const bool registered=test_harness::add("single_pass_coverage_matches_independent_two_pass_reference",coveragePass);}
