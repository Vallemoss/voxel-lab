// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/SurfaceFeatures.hpp"
#include <cassert>
#include <cmath>
#include "render/SceneSpace.hpp"
namespace voxel_tests::incremental_plant_placement {
int run(){
 TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});TerrainVisualCache chunks;PlantPlacementCache placements;
 for(int z:{-1,0})for(int x:{-1,0})assert(activateTerrainRegion(source,{x,0,z})==TerrainRegionStatus::Generated);
 for(int x:{-4,0,4,8,12}){
  auto expected=gatherSurfacePlants(source,{double(x),2,0},32);
  auto actual=gatherSurfacePlants(source,{double(x),2,0},32,&chunks,&placements);assert(actual==expected);
 }
 auto misses=placements.misses;auto expected=gatherSurfacePlants(source,{12,2,0},32);
 assert(gatherSurfacePlants(source,{12,2,0},32,&chunks,&placements)==expected);assert(placements.misses==misses&&placements.hits>0);
 auto plants=gatherSurfacePlants(source,{0,2,0},8,&chunks,&placements);
 for(auto& kind:plants)if(!kind.empty()){
  auto v=kind.front();auto point=renderToWorldPoint({v.x,v.y,v.z});GridPosition p{int(std::floor(point[0]+.5)),0,int(std::floor(point[2]+.5))};
  assert(setBlock(source.active,p.x,p.y,p.z,BlockType::Water));invalidateTerrainVisualCache(chunks,p);invalidatePlantPlacement(placements,p);break;
 }
 assert((gatherSurfacePlants(source,{0,2,0},8,&chunks,&placements)==gatherSurfacePlants(source,{0,2,0},8)));
 assert(placements.cells.size()<300);
return 0;
}
const bool registered=test_harness::add("incremental_plant_placement",run);
}
