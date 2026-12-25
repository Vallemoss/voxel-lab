// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/PlayerControls.hpp"
#include "world/World.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <numbers>
#include <limits>
namespace voxel_tests::walk_and_sprint {
int run(){
 for(double yaw:{0.,1.,-2.,std::numbers::pi})for(int f:{-1,0,1})for(int s:{-1,0,1})for(bool sprint:{false,true}){
  auto v=horizontalMovement(yaw,f,s,sprint);assert(v[1]==0);
  assert(std::abs(std::hypot(v[0],v[2])-((f||s)?sprint?PlayerSprintSpeed:PlayerWalkSpeed:0))<1e-10);
 }
 assert(horizontalMovement(std::numeric_limits<double>::quiet_NaN(),1,0,true)==CollisionVector{});
 World world;for(int x:{-1,0})for(int z:{-1,0})assert(ensureRegion(world,{x,0,z}));
 for(int z=-4;z<=4;++z)for(int x=-4;x<=20;++x)assert(setBlock(world,x,0,z,BlockType::Stone));
 for(bool sprint:{false,true})for(int fps:{30,60,144}){
  PlayerBody body;body.feet={0,.5,0};PlayerPhysicsState state;
  for(int i=0;i<fps;++i)assert(advancePlayerPhysics(world,body,state,horizontalMovement(0,1,0,sprint),false,1./fps).status==PlayerPhysicsStatus::Completed);
  assert(std::abs(body.feet[0]-(sprint?PlayerSprintSpeed:PlayerWalkSpeed))<1e-8);assert(state.grounded);
 }
 for(int y=1;y<=3;++y)for(int z=-1;z<=1;++z)assert(setBlock(world,3,y,z,BlockType::Stone));
 PlayerBody body;body.feet={0,.5,0};PlayerPhysicsState state;
 for(int i=0;i<120;++i)assert(advancePlayerPhysics(world,body,state,{PlayerSprintSpeed,0,0},false,PlayerPhysicsTick).status==PlayerPhysicsStatus::Completed);
 assert(body.feet[0]+body.width*.5<=2.5+1e-10);

 for(double speed:{PlayerWalkSpeed,PlayerSprintSpeed}){
  TerrainStream stream(TerrainSettings{1337,0,0,TerrainProfile::Classic});PlayerBody p;PlayerPhysicsState physics;
  assert(resetTerrainStream(stream,p)==StreamStatus::Updated);stream.regions.active.changes.chunks.clear();
  for(int direction:{1,-1})for(int frame=0;frame<240;++frame){
   auto moved=advancePlayerPhysics(stream.regions.active,p,physics,{speed*direction,0,0},false,1./60);
   assert(moved.status==PlayerPhysicsStatus::Completed&&physics.grounded&&!moved.motion.blocked[0]);
   auto shifted=followTerrainPlayer(stream,p);assert(shifted==StreamStatus::Stable||shifted==StreamStatus::Updated);
   stream.regions.active.changes.chunks.clear();
  }
  assert(std::abs(p.feet[0])<1e-7);
 }
return 0;
}
const bool registered=test_harness::add("walk_and_sprint",run);
}
