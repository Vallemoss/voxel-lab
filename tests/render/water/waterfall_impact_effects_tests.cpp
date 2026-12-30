// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/water/WaterEffects.hpp"
#include "render/SceneSpace.hpp"
#include <cassert>
#include <cmath>
namespace {int run(){
 World world;assert(ensureRegion(world,{0,0,0}));
 for(int z=4;z<=6;++z)for(int x=4;x<=6;++x)assert(setBlock(world,x,3,z,BlockType::Water));
 assert(gatherWaterfallEffects(world,{5,6,5}).impacts.empty());
 for(int y=4;y<=6;++y)assert(setBlock(world,5,y,5,BlockType::WaterFalling));
 auto shortFall=gatherWaterfallEffects(world,{5,6,5});assert(shortFall.impacts.size()==1&&shortFall.crests.empty());
 assert(setBlock(world,5,7,5,BlockType::Water));
 auto tall=gatherWaterfallEffects(world,{5,6,5});assert(tall.impacts.size()==1&&tall.crests.size()==1);
 const auto crest=renderToWorldPoint({tall.crests[0].x,tall.crests[0].y,tall.crests[0].z});
 const auto impact=renderToWorldPoint({tall.impacts[0].x,tall.impacts[0].y,tall.impacts[0].z});
 assert(std::abs(crest[1]-7.4)<.001&&std::abs(impact[1]-3.42)<.001);
 for(int y=7;y<15;++y)assert(setBlock(world,5,y,5,BlockType::WaterFalling));
 assert(!gatherWaterfallEffects(world,{5,6,5}).spray.empty());
 assert(setBlock(world,5,2,5,BlockType::Water));
 assert(gatherWaterfallEffects(world,{5,6,5}).impacts.size()==2);
 assert(setBlock(world,5,4,5,BlockType::Air));assert(gatherWaterfallEffects(world,{5,6,5}).impacts.empty());
 assert(gatherWaterfallEffects(world,{5,6,5},129).crests.empty());
 return 0;
}const bool registered=test_harness::add("waterfalls_separate_crests_over_three_blocks_from_receiving_ripples",run);}
