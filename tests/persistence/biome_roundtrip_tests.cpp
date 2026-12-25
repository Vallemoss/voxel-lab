// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainStream.hpp"
#include "terrain/TerrainChunk.hpp"
#include "persistence/Save.hpp"
#include "diagnostics/Benchmark.hpp"
#include <cassert>
namespace voxel_tests::biome_roundtrip {
int run(){
 for(auto profile:{TerrainProfile::Wilds,TerrainProfile::Plains,TerrainProfile::Highlands})for(unsigned seed:{0u,1337u,4294967295u}){
  auto settings=terrainPreset(profile,seed);TerrainStream stream(settings);PlayerBody player;
  assert(resetTerrainStream(stream,player)==StreamStatus::Updated&&terrainBodyFits(stream.regions.active,player));
  int height=0;assert(sampleTerrainHeight(settings,0,0,height));
  assert(setBlock(stream.regions.active,0,height,0,BlockType::Dirt));
  WorldSave save;assert(captureWorldSave(stream.regions,save));auto bytes=encodeWorldSave(save);WorldSave decoded;
  assert(!bytes.empty()&&decodeWorldSave(bytes,decoded)&&decoded.settings.profile==profile);
  auto restored=restoreWorldSave(decoded);assert(restored&&getBlock(restored->active,0,height,0)==BlockType::Dirt);
  WorldSave again;assert(captureWorldSave(*restored,again)&&encodeWorldSave(again)==bytes);
  save.edits.push_back({{16,-257,0},BlockType::Air});assert(!validWorldSave(save));
  for(int cy:{-16,-8,-1,0,7,15,16}){Chunk chunk;assert(sampleTerrainChunk(settings,{-1,cy,1},chunk)==TerrainChunkStatus::Ready);
   for(int y=0;y<16;++y)for(int z=0;z<16;z+=3)for(int x=0;x<16;x+=3){BlockType b;assert(sampleTerrainBlock(settings,{-16+x,cy*16+y,16+z},b)&&b==getChunkBlock(chunk,x,y,z));}}
 }
 for(const char* name:{"wilds","plains","highlands"}){const char* args[]={"voxel","--world",name};assert(parseBenchmarkArguments(3,args).valid);}
return 0;
}
const bool registered=test_harness::add("biome_roundtrip",run);
}
