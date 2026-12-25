// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/LandscapeFields.hpp"
#include "terrain/NoiseFields.hpp"
#include <cassert>
#include <limits>
#include <cstdlib>
namespace voxel_tests::landscape_fields {
int run(){
 bool different=false,land=false,ocean=false;
 for(int z=-4096;z<=4096;z+=61)for(int x=-4096;x<=4096;x+=61){
  auto a=sampleLandscapeFields(1337,x,z),b=sampleLandscapeFields(1337,x,z),c=sampleLandscapeFields(1338,x,z);
  assert(a.height==b.height&&a.continentalness==b.continentalness);
  assert(a.height>=-200&&a.height<=200&&a.moisture>=0&&a.moisture<=255&&a.highlandWeight>=0&&a.highlandWeight<=256);
  different|=a.height!=c.height;land|=a.height>=0;ocean|=a.ocean;
 }
 assert(different&&land&&ocean);
 for(int x:{std::numeric_limits<int>::min(),-33,-32,-17,-16,-1,0,15,16,31,32,std::numeric_limits<int>::max()}){
  auto a=sampleLandscapeFields(1337,x,x,BiomeMode::Plains),b=sampleLandscapeFields(1337,x,x,BiomeMode::Highlands);
  assert(a.highlandWeight==0&&b.highlandWeight==256);
  auto n=gradientNoise3D(42,x,-256,x,64);assert(n>=0&&n<NoiseOne);
 }
 for(int x=-1024;x<1024;++x){auto a=gradientNoise2D(9,x,33,64),b=gradientNoise2D(9,x+1,33,64);assert(std::abs(a-b)<4096);}
return 0;
}
const bool registered=test_harness::add("landscape_fields",run);
}
