// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "player/WaterContact.hpp"
#include "player/PlayerPhysics.hpp"
#include <cassert>
namespace {int run(){
 World world;assert(ensureRegion(world,{0,0,0}));
 for(int x=0;x<12;++x)for(int z=0;z<12;++z){assert(setBlock(world,x,0,z,BlockType::Stone));for(int y=1;y<8;++y)assert(setBlock(world,x,y,z,BlockType::Water));}
 PlayerBody body;body.feet={5,2,5};assert(waterContact(world,body).fraction>.99&&waterContact(world,body).eyes);
 assert(waterAtPoint(world,{5,7.39,5})&&!waterAtPoint(world,{5,7.41,5}));
 PlayerPhysicsState state;
 for(int i=0;i<120;++i)assert(advancePlayerPhysics(world,body,state,{},false,PlayerPhysicsTick,CollisionDefaultCellLimit,true).status==PlayerPhysicsStatus::Completed);
 assert(state.swimming&&body.feet[1]>3);
 state={};body.feet={5,5,5};state.verticalVelocity=-30;
 for(int i=0;i<60;++i)assert(advancePlayerPhysics(world,body,state,{6,0,0},false,PlayerPhysicsTick).status==PlayerPhysicsStatus::Completed);
 assert(state.verticalVelocity>-4&&body.feet[0]>6.4&&body.feet[0]<6.6);
 auto contact=waterContact(world,body);assert(contact.fraction>0);setPlayerFlying(state,true);assert(advancePlayerPhysics(world,body,state,{0,10,0},false,PlayerPhysicsTick).status==PlayerPhysicsStatus::Completed&&!state.swimming);
 assert(waterCurrent(world,5,7,5)==CollisionVector{});
 for(int y=8;y<16;++y)assert(setBlock(world,4,y,5,BlockType::WaterFalling));
 assert(waterCurrent(world,5,7,5)[0]>0);
 assert(waterCurrent(world,4,8,5)[1]<0);
 for(int y=8;y<16;++y)assert(setBlock(world,4,y,5,BlockType::Air));
 PlayerBody swimmer;
 swimmer.feet={5,2,5};
 PlayerPhysicsState fast;
 auto step=[&](bool toggle,double dt=PlayerPhysicsTick,double pitch=0.,int forward=0){
     const auto result=advancePlayerPhysics(world,swimmer,fast,{6.*forward,0,0},false,dt,
        CollisionDefaultCellLimit,false,{toggle,pitch,forward});
     assert(result.status==PlayerPhysicsStatus::Completed);
 };
 step(true,0.);
 assert(fast.fastSwim && !fast.compactPose);
 for(int i=0;i<60;++i)step(false,PlayerPhysicsTick,0.,1);
 assert(fast.compactPose && swimmer.height==.6 && std::abs(swimmer.feet[0]-8)<1e-6);
 const auto before=swimmer.feet;
 assert(advancePlayerPhysics(world,swimmer,fast,{10,0,0},false,PlayerPhysicsTick,
     CollisionDefaultCellLimit,true).status==PlayerPhysicsStatus::Completed);
 const auto dx=swimmer.feet[0]-before[0],dy=swimmer.feet[1]-before[1];
 assert(dx>0 && dy>0 && std::abs(std::hypot(dx,dy)-PlayerWalkSpeed*PlayerPhysicsTick)<1e-8);
 const double y=swimmer.feet[1];
 step(false,PlayerPhysicsTick,-.6,1);
 assert(swimmer.feet[1]<y);
 step(true);
 assert(!fast.fastSwim && !fast.compactPose && swimmer.height==1.8);
 step(true);
 setPlayerFlying(fast,true);
 step(false);
 assert(!fast.fastSwim && !fast.compactPose && swimmer.height==1.8);
 setPlayerFlying(fast,false);
 swimmer.feet={5,.5,5};
 step(true);
 swimmer.feet={5,.5,5};
 assert(setBlock(world,5,2,5,BlockType::Stone));
 step(true);
 assert(!fast.fastSwim && fast.compactPose && swimmer.height==.6);
 assert(setBlock(world,5,2,5,BlockType::Air));
 step(false);
 assert(!fast.compactPose && swimmer.height==1.8);
 swimmer.feet={5,3,5};
 step(true);
 assert(fast.fastSwim);
 swimmer.feet={5,10,5};
 step(false);
 assert(!fast.fastSwim && !fast.compactPose && swimmer.height==1.8);
 step(true);
 assert(!fast.fastSwim && !fast.compactPose);
 return 0;
}const bool registered=test_harness::add("water_immersion_source_surface_drag_swim_and_flight_are_independent",run);}
