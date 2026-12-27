// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/TerrainStream.hpp"
#include "terrain/TerrainScene.hpp"
#include <cmath>
#include <cassert>
namespace voxel_tests::submerged_columns_and_spawn {
int run(){
 auto settings=terrainPreset(TerrainProfile::Meadow,1337);settings.minimumSurfaceY=settings.maximumSurfaceY=-8;
 Chunk chunk;assert(sampleTerrainChunk(settings,{0,0,0},chunk)==TerrainChunkStatus::Ready);
 assert(getChunkBlock(chunk,0,0,0)==BlockType::Water&&getChunkBlock(chunk,0,1,0)==BlockType::Air);
 for(auto profile:{TerrainProfile::Natural,TerrainProfile::Meadow,TerrainProfile::Crags,TerrainProfile::Geology}){
  TerrainStream stream(terrainPreset(profile,1337));PlayerBody body;
  assert(resetTerrainStream(stream,body)==StreamStatus::Updated);
  auto ground=queryBlock(stream.regions.active,int(body.feet[0]),int(body.feet[1]-.5),int(body.feet[2]));
  assert(ground.status==BlockQueryStatus::Available&&isOpaqueFullCube(ground.type));
  if(profile==TerrainProfile::Geology){
   // The canonical catchment corner at origin is dry for every seed. Force an
   // edited shallow channel there to exercise actual stored-fluid avoidance.
   for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x){int h;assert(sampleTerrainHeight(stream.regions.settings,x,z,h));assert(setBlock(stream.regions.active,x,h+1,z,BlockType::Water));}
   PlayerBody dry;assert(trySpawnTerrainPlayer(stream.regions.active,dry).status==TerrainSpawnStatus::Placed);
   assert(std::abs(dry.feet[0])>=3||std::abs(dry.feet[2])>=3);
   auto support=queryBlock(stream.regions.active,int(dry.feet[0]),int(dry.feet[1]-.5),int(dry.feet[2]));assert(support.status==BlockQueryStatus::Available&&isOpaqueFullCube(support.type));
  }
 }
return 0;
}
const bool registered=test_harness::add("submerged_columns_and_spawn",run);
}
