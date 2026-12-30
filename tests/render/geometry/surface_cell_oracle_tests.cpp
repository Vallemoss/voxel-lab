// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include <cassert>
namespace voxel_tests::surface_cell_oracle {
int run(){
 for(auto profile:{TerrainProfile::Classic,TerrainProfile::Reaches,TerrainProfile::Natural,TerrainProfile::Crags}){
  TerrainRegionSet source(terrainPreset(profile,1337));TerrainVisualCache cache;
  for(int x:{-17,-1,0,16,35})for(int z:{-16,0,19}){
   int height=0;assert(sampleTerrainHeight(source.settings,x,z,height));
   for(int y=height-1;y<=height+2;++y){
    auto address=splitBlockPosition({x,y,z});Chunk reference;assert(readTerrainVisualChunk(source,address.chunk,reference,&cache));
    assert(readTerrainVisualCell(source,{x,y,z},height)==getChunkBlock(reference,address.local.x,address.local.y,address.local.z));
   }
  }
 }
 TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});
 assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);assert(setBlock(source.active,1,0,1,BlockType::Water));
 assert(readTerrainVisualCell(source,{1,0,1},0)==BlockType::Water);
return 0;
}
const bool registered=test_harness::add("surface_cell_oracle",run);
}
