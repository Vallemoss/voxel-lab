// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/LandformSurvey.hpp"
#include "terrain/TerrainChunk.hpp"
#include <cassert>
#include <array>
#include <iostream>
namespace voxel_tests::landform_survey {
std::uint64_t fingerprint(TerrainProfile p){
 auto s=terrainPreset(p,1337);std::uint64_t hash=1469598103934665603ull;
 for(int z=-513;z<=513;z+=57)for(int x=-513;x<=513;x+=61){int h;assert(sampleTerrainHeight(s,x,z,h));
  for(int y:{-239,-17,0,32,h-4,h-1,h,h+1}){auto t=terrainLayer(s,{x,y,z},h);hash^=std::uint32_t(h);hash*=1099511628211ull;hash^=unsigned(t);hash*=1099511628211ull;}}
 return hash;
}
int run(){
 for(auto p:{TerrainProfile::Natural,TerrainProfile::Meadow,TerrainProfile::Crags}){
  auto s=terrainPreset(p,1337);
  for(int z:{INT32_MIN,-1025,-1024,-17,-16,-1,0,15,16,1023,1024,INT32_MAX})for(int x:{INT32_MIN,-1025,-1024,-17,-16,-1,0,15,16,1023,1024,INT32_MAX}){
   auto a=surveyLandform(s,x,z),b=surveyLandform(s,x,z);assert(a.supported&&a.height==b.height&&a.curvature==b.curvature&&a.soilDepth==b.soilDepth);
   assert(a.slope>=0&&a.moisture>=0&&a.moisture<=255&&a.soilDepth>=0&&a.soilDepth<=8);
   int h;assert(sampleTerrainHeight(s,x,z,h)&&h==a.height);assert(a.surface==terrainLayer(s,{x,h,z},h));
  }
  constexpr std::array<std::uint64_t,3> golden{10323466468460135317ull,15448573235467881595ull,14073954189134750419ull};
  assert(fingerprint(p)==golden[unsigned(p)-11]);
 }
 assert(!surveyLandform(terrainPreset(TerrainProfile::Classic,1337),0,0).supported);
 return 0;
}
const bool registered=test_harness::add("landform_survey",run);
}
