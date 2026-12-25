// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/TerrainRegions.hpp"
#include "terrain/BiomeFields.hpp"
#include <cassert>
#include <limits>
#include <string>
namespace voxel_tests::biome_generation {
int run(){
 for(auto profile:{TerrainProfile::Wilds,TerrainProfile::Plains,TerrainProfile::Highlands}) {
  auto s=terrainPreset(profile,1337);assert(validTerrainSettings(s)&&hasSignedTerrain(profile));
  TerrainRegionSet regions(s);assert(regions.inactiveLimit==32&&regions.active.minimumY==-256);
  int grass=0,rock=0,air=0;
  for(int z=-192;z<=192;z+=3)for(int x=-192;x<=192;x+=3){
   int h=0;assert(sampleTerrainHeight(s,x,z,h));TerrainColumn c;assert(sampleTerrainColumn(s,{x,h-15,z},c));
   for(int i=0;i<16;++i){BlockType b;assert(sampleTerrainBlock(s,{x,h-15+i,z},b));assert(c[i]==b);}
   if(c[15]==BlockType::Grass)++grass;else if(c[15]==BlockType::Stone)++rock;else if(c[15]==BlockType::Air)++air;
   auto mode=profile==TerrainProfile::Plains?BiomeMode::Plains:profile==TerrainProfile::Highlands?BiomeMode::Highlands:BiomeMode::Natural;
   auto fields=sampleBiomeFields(s.seed,x,z,mode);
   if(!fields.entranceCandidate){assert(c[14]==BlockType::Dirt&&c[12]==BlockType::Dirt&&c[11]==BlockType::Stone);}
  }
  assert(grass>0&&air*1000<(grass+rock+air)*3);
  if(profile==TerrainProfile::Plains)assert(rock==0);else assert(rock>0);
  for(int x:{std::numeric_limits<int>::min(),std::numeric_limits<int>::max()}) {
   BlockType b;assert(sampleTerrainBlock(s,{x,-256,x},b)&&b==BlockType::Stone);
  }
 }
 assert(terrainName(TerrainProfile::Wilds)==std::string("wilds"));
return 0;
}
const bool registered=test_harness::add("biome_generation",run);
}
