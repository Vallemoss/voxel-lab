// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "world/WaterSimulation.hpp"
#include <cassert>
namespace {int run(){
 World world;assert(ensureRegion(world,{0,0,0}));for(int z=0;z<32;++z)for(int x=0;x<32;++x)assert(setBlock(world,x,0,z,BlockType::Stone));
 WaterSimulation simulation;simulation.sourceConversion=false;assert(setBlock(world,16,1,16,BlockType::Water));simulation.notify({16,1,16});
 for(int i=0;i<60;++i){auto step=simulation.advance(world,.25,4096);assert(step.processed<=4096&&step.queued<=WaterSimulation::QueueLimit);}
 for(int d=1;d<=7;++d){assert(waterStrength(getBlock(world,16+d,1,16))==8-unsigned(d));}
 assert(getBlock(world,24,1,16)==BlockType::Air);
 assert(setBlock(world,16,1,16,BlockType::Air));simulation.notify({16,1,16});for(int i=0;i<80;++i)simulation.advance(world,.25,4096);
 for(int z=0;z<32;++z)for(int x=0;x<32;++x)assert(!isWater(getBlock(world,x,1,z)));
 assert(setBlock(world,4,8,4,BlockType::Water));simulation.notify({4,8,4});for(int i=0;i<40;++i)simulation.advance(world,.25,4096);assert(getBlock(world,4,2,4)==BlockType::WaterFalling&&isWater(getBlock(world,5,1,4)));
 assert(setBlock(world,28,1,16,BlockType::Water));simulation.notify({28,1,16});for(int i=0;i<40;++i)simulation.advance(world,.25,4096);assert(world.regions.size()==1);
 WaterSimulation conversion;assert(setBlock(world,16,1,16,BlockType::Water)&&setBlock(world,18,1,16,BlockType::Water));conversion.notify({17,1,16});for(int i=0;i<10;++i)conversion.advance(world,.25,4096);assert(getBlock(world,17,1,16)==BlockType::Water);
 conversion.notify({INT32_MAX,INT32_MIN,0});auto before=conversion.queued();assert(conversion.advance(world,-1).processed==0&&conversion.queued()==before);
 // A one-cell hole in a deep pool still refills when all four sides feed it.
 World pool;
 assert(ensureRegion(pool,{0,0,0}));
 for(int z=0;z<32;++z)for(int x=0;x<32;++x)for(int y=0;y<2;++y)
  assert(setBlock(pool,x,y,z,BlockType::Water));
 assert(setBlock(pool,16,1,16,BlockType::Air));
 WaterSimulation fill;
 fill.notify({16,1,16});
 fill.advance(pool,.25,4096);
 assert(getBlock(pool,16,1,16)==BlockType::Water);
 // Negative seam. Wake the missing target without another source edit.
 World edge;
 assert(ensureRegion(edge,{0,0,0}));
 assert(setBlock(edge,0,3,4,BlockType::Water));
 assert(setBlock(edge,0,2,4,BlockType::Stone));
 WaterSimulation border;
 border.notify({-1,3,4});
 for(int i=0;i<8;++i)assert(border.advance(edge,.25,1).processed<=1);
 assert(border.deferred()>0);
 assert(ensureRegion(edge,{-1,0,0}));
 for(int i=0;i<30;++i)assert(border.advance(edge,.25,2).processed<=2);
 assert(isWater(getBlock(edge,-1,3,4)));
 return 0;
}const bool registered=test_harness::add("scheduled_water_spreads_seven_drains_falls_converts_and_respects_unknown",run);}
