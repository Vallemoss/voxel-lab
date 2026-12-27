// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "HorizonCache.hpp"
#include <optional>
struct HorizonUploadStamp {
 std::uint64_t serial=0;int step=1;bool volumetric=false,resident=false;
};
struct HorizonCoverageState {
 int requested=0,prepared=-1,presented=-1,fallback=-1;
};
// Lookup returns only actual resident GPU uploads. The CPU oracle is also usable
// with deterministic stamps in tests; no GL handles or optimistic tile counts.
template<class Lookup,class NativeOwner> HorizonCoverageState inspectHorizonCoverage(const HorizonCache& cache,Lookup&& lookup,NativeOwner&& nativeOwner){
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

template<class Lookup> HorizonCoverageState inspectHorizonCoverage(const HorizonCache& cache,Lookup&& lookup){return inspectHorizonCoverage(cache,std::forward<Lookup>(lookup),[](HorizonKey){return false;});}
