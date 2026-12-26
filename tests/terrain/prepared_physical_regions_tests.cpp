// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainRegions.hpp"
#include <cassert>
namespace voxel_tests::prepared_physical_regions {
int run(){
 for(auto profile:{TerrainProfile::Reaches,TerrainProfile::Natural,TerrainProfile::Meadow,TerrainProfile::Crags}){
  TerrainRegionSet set(terrainPreset(profile,1337));
  for(auto region: {GridPosition{-1,-8,0},GridPosition{0,0,-1},GridPosition{1,1,1}}){
   assert(activateTerrainRegion(set,region)==TerrainRegionStatus::Generated);
   const auto* stored=findRegion(set.active,region);assert(stored);
   for(int y=0;y<2;++y)for(int z=0;z<2;++z)for(int x=0;x<2;++x){
    GridPosition key{region.x*2+x,region.y*2+y,region.z*2+z};
    Chunk expected;assert(sampleTerrainChunk(set.settings,key,expected)==TerrainChunkStatus::Ready);
    assert(findRegionChunk(*stored,key)->blocks==expected.blocks);
   }
  }
 }
return 0;
}
const bool registered=test_harness::add("prepared_physical_regions",run);
}
