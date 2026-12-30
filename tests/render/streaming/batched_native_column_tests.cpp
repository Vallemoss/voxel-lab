// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include <cassert>
namespace voxel_tests::batched_native_column {
int run(){
 for(auto profile:{TerrainProfile::Reaches,TerrainProfile::Natural,TerrainProfile::Crags}){
  TerrainRegionSet source(terrainPreset(profile,1337));TerrainVisualCache cache;cache.verticalBatching=true;
  for(int y=-16;y<=16;++y){
   Chunk a,b;assert(readTerrainVisualChunk(source,{-1,y,0},a,&cache));assert(readTerrainVisualChunk(source,{-1,y,0},b));assert(a.blocks==b.blocks);
  }
  assert(cache.primedColumns==1&&cache.chunks.size()==33);
  assert(activateTerrainRegion(source,{-1,-1,0})==TerrainRegionStatus::Generated);
  assert(setBlock(source.active,-1,-1,0,BlockType::OakPlanks));invalidateTerrainVisualCache(cache,{-1,-1,0});
  Chunk edited;assert(readTerrainVisualChunk(source,{-1,-1,0},edited,&cache));assert(getChunkBlock(edited,15,15,0)==BlockType::OakPlanks);
 }
return 0;
}
const bool registered=test_harness::add("batched_native_column",run);
}
