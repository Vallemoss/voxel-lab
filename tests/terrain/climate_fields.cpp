// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "terrain/Climate.hpp"
#include <limits>
namespace voxel_tests::climate_fields {
int run(){
int changed=0;bool biomes[3]{};
for(int z=-256;z<256;z+=7)for(int x=-256;x<256;x+=7){
auto a=sampleClimate(1337,x,z),b=sampleClimate(1337,x,z),c=sampleClimate(42,x,z);
assert(a.moisture==b.moisture && a.temperature==b.temperature);
assert(a.moisture>=0 && a.moisture<=255 && a.temperature>=0 && a.temperature<=255);
changed+=a.moisture!=c.moisture;biomes[int(a.biome)]=true;
}
assert(changed>100 && biomes[0] && biomes[1] && biomes[2]);
for(int x:{std::numeric_limits<int>::min(),std::numeric_limits<int>::max()})
assert(sampleClimate(1,x,x).temperature>=0);
return 0;
}
const bool registered=test_harness::add("climate_fields",run);
}
