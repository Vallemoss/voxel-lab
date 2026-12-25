// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/LandscapeFields.hpp"
#include <cassert>
namespace voxel_tests::landscape_materials {
int run(){
 std::size_t grass=0,rock=0,water=0;
 for(auto profile:{TerrainProfile::Natural,TerrainProfile::Meadow,TerrainProfile::Crags}){
  auto s=terrainPreset(profile,1337);assert(validTerrainSettings(s));
  for(int z=-1024;z<1024;z+=47)for(int x=-1024;x<1024;x+=43){
   int height;assert(sampleTerrainHeight(s,x,z,height));auto top=terrainLayer(s,{x,height,z},height);
   if(top==BlockType::Grass){++grass;for(int d=1;d<=3;++d)assert(terrainLayer(s,{x,height-d,z},height)==BlockType::Dirt);}
   rock+=top==BlockType::Stone;
   if(height<0){++water;assert(top==BlockType::Sand&&terrainLayer(s,{x,0,z},height)==BlockType::Water);}
   for(int y:{-256,-239,-232,-17,0,73,256}){
    TerrainColumn column;auto base=splitBlockPosition({x,y,z}).chunk.y*16;
    assert(sampleTerrainColumn(s,{x,base,z},column));assert(column[y-base]==terrainLayer(s,{x,y,z},height));
   }
  }
 }
 assert(grass>rock*2&&rock>0&&water>0);
 assert(!isCollidableBlock(BlockType::Water)&&!isRayTargetBlock(BlockType::Water)&&isCollidableBlock(BlockType::Stone));
return 0;
}
const bool registered=test_harness::add("landscape_materials",run);
}
