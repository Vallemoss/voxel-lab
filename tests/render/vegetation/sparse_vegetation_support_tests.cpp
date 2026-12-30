// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/vegetation/SurfaceFeatures.hpp"
#include "render/SceneSpace.hpp"
#include <cassert>
#include <cmath>
namespace voxel_tests::sparse_vegetation_support {
int run(){
 for(unsigned seed:{1u,42u,1337u,2026u}){
  TerrainRegionSet source(TerrainSettings{seed,0,0,TerrainProfile::Classic});
  auto plants=gatherSurfacePlants(source,{0,2,0},32);std::size_t count=0,flowers=0;
  for(unsigned kind=0;kind<5;++kind){count+=plants[kind].size();if(kind>=2)flowers+=plants[kind].size();}
  assert(count>10&&count<150&&flowers<count/8+1);
 }
 TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});
 assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 PlantPlacementCache cache;auto first=gatherSurfacePlants(source,{8,2,8},8,&cache);
 std::size_t count=0;PlantInstance candidate{};bool found=false;
 for(auto& kind:first){count+=kind.size();if(!kind.empty()){candidate=kind.front();found=true;}}
 assert(found);auto position=renderToWorldPoint({candidate.x,candidate.y,candidate.z});
 int x=int(std::floor(position[0]+.5)),z=int(std::floor(position[2]+.5));
 assert(setBlock(source.active,x,0,z,BlockType::Water));invalidatePlantPlacement(cache,{x,0,z});
 auto second=gatherSurfacePlants(source,{8,2,8},8,&cache);std::size_t after=0;for(auto& kind:second)after+=kind.size();
 assert(after+1==count);
return 0;
}
const bool registered=test_harness::add("sparse_vegetation_support",run);
}
