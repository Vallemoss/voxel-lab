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
 for(int radius=0;radius<=cache.radius;++radius){
  bool desiredComplete=true,fallbackComplete=true;
  for(int z=-radius;z<=radius&&fallbackComplete;++z)for(int x=-radius;x<=radius;++x){
   if(std::max(std::abs(x),std::abs(z))!=radius)continue;
   const HorizonKey key{cache.centerX+x,cache.centerZ+z};if(nativeOwner(key))continue;
   const auto tile=cache.tiles.find(key);
   if(tile==cache.tiles.end()||cache.dirty.contains(key)){fallbackComplete=false;break;}
   const auto& mesh=tile->second.mesh;auto stamp=lookup(key);
   if(!mesh.ready||mesh.chunkX!=key[0]||mesh.chunkZ!=key[1]||mesh.volumetric!=cache.volumeMode||mesh.exactVoxels!=cache.exactVoxels||!stamp||!stamp->resident||stamp->serial!=tile->second.serial||stamp->step!=mesh.step||stamp->volumetric!=mesh.volumetric){fallbackComplete=false;break;}
   const int ring=std::max(std::abs(key[0]-cache.centerX),std::abs(key[1]-cache.centerZ));
   const int wanted=cache.exactVoxels?1:cache.volumeMode?4:surfaceHorizonStep(ring,mesh.step);
   if(tile->second.preparedRevision!=cache.revision||mesh.step!=wanted)desiredComplete=false;
  }
  if(!fallbackComplete)break;
  state.fallback=radius;
  if(desiredComplete&&state.presented==radius-1)state.presented=radius;
 }
 return state;
}

template<class Lookup> HorizonCoverageState inspectHorizonCoverage(const HorizonCache& cache,Lookup&& lookup){return inspectHorizonCoverage(cache,std::forward<Lookup>(lookup),[](HorizonKey){return false;});}
