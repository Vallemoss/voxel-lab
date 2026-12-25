// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/WaterEffects.hpp"
#include <cassert>
namespace voxel_tests::waterfall_impact_effects {
int run(){
 World world;assert(ensureRegion(world,{0,0,0}));
 for(int z=4;z<=6;++z)for(int x=4;x<=6;++x)assert(setBlock(world,x,3,z,BlockType::Water));
 assert(gatherWaterImpacts(world,{5,6,5}).empty());
 for(int y=4;y<=8;++y)assert(setBlock(world,5,y,5,BlockType::Water));
 auto impacts=gatherWaterImpacts(world,{5,6,5});assert(impacts.size()==1);
 assert(setBlock(world,5,4,5,BlockType::Air));assert(gatherWaterImpacts(world,{5,6,5}).empty());
 assert(gatherWaterImpacts(world,{5,6,5},33).empty());
return 0;
}
const bool registered=test_harness::add("waterfall_impact_effects",run);
}
