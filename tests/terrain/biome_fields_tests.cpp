// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/BiomeFields.hpp"
#include <cassert>
namespace voxel_tests::biome_fields {
int run(){
 bool plains=false,highlands=false,outcrop=false,swale=false;
 for(int z=-1024;z<=1024;z+=7)for(int x=-1024;x<=1024;x+=7){
  auto a=sampleBiomeFields(1337,x,z),b=sampleBiomeFields(1337,x,z);assert(a.height==b.height&&a.highlandWeight==b.highlandWeight);
  assert(a.highlandWeight>=0&&a.highlandWeight<=256&&a.moisture>=0&&a.moisture<=255&&a.temperature>=0&&a.temperature<=255);
  plains|=a.biome==SurfaceBiome::Plains;highlands|=a.biome==SurfaceBiome::Highlands;outcrop|=a.outcropHeight>0;swale|=a.drySwale;
 }
 assert(plains&&highlands&&outcrop&&swale);
 for(int z=-200;z<200;z+=11)for(int x=-200;x<200;x+=11){auto p=sampleBiomeFields(1337,x,z,BiomeMode::Plains),h=sampleBiomeFields(1337,x,z,BiomeMode::Highlands);assert(p.highlandWeight==0&&h.highlandWeight==256&&p.height<24&&h.height>=32);}
return 0;
}
const bool registered=test_harness::add("biome_fields",run);
}
