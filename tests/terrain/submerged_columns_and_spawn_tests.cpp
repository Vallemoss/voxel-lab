// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
namespace voxel_tests::submerged_columns_and_spawn {
int run(){
 auto settings=terrainPreset(TerrainProfile::Meadow,1337);settings.minimumSurfaceY=settings.maximumSurfaceY=-8;
 Chunk chunk;assert(sampleTerrainChunk(settings,{0,0,0},chunk)==TerrainChunkStatus::Ready);
 assert(getChunkBlock(chunk,0,0,0)==BlockType::Water&&getChunkBlock(chunk,0,1,0)==BlockType::Air);
 for(auto profile:{TerrainProfile::Natural,TerrainProfile::Meadow,TerrainProfile::Crags}){
  TerrainStream stream(terrainPreset(profile,1337));PlayerBody body;
  assert(resetTerrainStream(stream,body)==StreamStatus::Updated);
  auto ground=queryBlock(stream.regions.active,int(body.feet[0]),int(body.feet[1]-.5),int(body.feet[2]));
  assert(ground.status==BlockQueryStatus::Available&&isOpaqueFullCube(ground.type));
 }
return 0;
}
const bool registered=test_harness::add("submerged_columns_and_spawn",run);
}
