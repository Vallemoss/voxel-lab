// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include <array>
#include <cassert>
namespace voxel_tests::legacy_profile_goldens {
int run(){
 // Recorded from clean pre-154 CPU terrain library at 5c7e9da (same legacy samplers as 3.144).
 constexpr std::array<std::uint64_t,13> expected{16436937201372026105ull,11163980595917969622ull,562993036359209971ull,8437013725543253302ull,14188639357873583004ull,1286776635111280672ull,3657748601551148358ull,105766843288329713ull,11165217004078365407ull,8680315368487761085ull,11015508476116876677ull,15531155715088823653ull,16508536718662861156ull};
 for(unsigned id=1;id<=13;++id){std::uint64_t hash=1469598103934665603ull;
  for(auto seed:{0u,1337u,0xffffffffu}){auto settings=terrainPreset(static_cast<TerrainProfile>(id),seed);
   for(int z:{INT32_MIN,-2049,-257,-1,0,255,2048,INT32_MAX})for(int x:{INT32_MIN,-2049,-257,-1,0,255,2048,INT32_MAX}){
    int height;assert(sampleTerrainHeight(settings,x,z,height));for(unsigned b=0;b<4;++b){hash^=(std::uint32_t(height)>>(b*8))&255;hash*=1099511628211ull;}
    std::array<BlockType,513> cells;assert(sampleTerrainRange(settings,x,z,-256,cells));for(auto cell:cells){hash^=unsigned(cell);hash*=1099511628211ull;}
   }
  }
  assert(hash==expected[id-1]);
 }
 return 0;
}
const bool registered=test_harness::add("legacy_profile_goldens",run);
}
