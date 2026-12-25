// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include <array>
#include <cassert>
namespace voxel_tests::prepared_vertical_ranges {
int run(){
 for(auto profile:{TerrainProfile::Classic,TerrainProfile::Reaches,TerrainProfile::Wilds,TerrainProfile::Natural,TerrainProfile::Crags}){
  auto settings=terrainPreset(profile,1337);
  for(int x:{-35,-1,0,19,74})for(int z:{-17,11}){
   std::array<BlockType,513> range;assert(sampleTerrainRange(settings,x,z,-256,range));
   for(int base=-256;base<=256;base+=16){
    TerrainColumn reference;assert(sampleTerrainColumn(settings,{x,base,z},reference));
    for(int j=0;j<16&&base+j<=256;++j)assert(range[base+j+256]==reference[j]);
   }
  }
 }
 std::array<BlockType,1> keep{BlockType::OakPlanks};
 assert(!sampleTerrainRange(TerrainSettings{},0,0,INT32_MAX,std::span<BlockType>()));
 assert(keep[0]==BlockType::OakPlanks);
return 0;
}
const bool registered=test_harness::add("prepared_vertical_ranges",run);
}
