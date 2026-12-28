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
 return 0;
}const bool registered=test_harness::add("water_immersion_source_surface_drag_swim_and_flight_are_independent",run);}
