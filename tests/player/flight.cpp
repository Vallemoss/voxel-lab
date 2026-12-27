// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/PlayerControls.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <cmath>
namespace {
int flightTest(){
 FlightTapState tap;assert(!flightDoubleTap(tap,true,0));assert(!flightDoubleTap(tap,false,.1));assert(flightDoubleTap(tap,true,.1));
 assert(!flightDoubleTap(tap,true,.1));assert(!flightDoubleTap(tap,true,.29));
 flightDoubleTap(tap,false,0,false);assert(!flightDoubleTap(tap,true,.01));
 auto v=flightMovement(0,1,1,1);assert(std::abs(std::hypot(v[0],v[1],v[2])-PlayerFlightSpeed)<1e-9);
 World w;assert(ensureRegion(w,{0,0,0}));w.changes.chunks.clear();PlayerBody b;b.feet={8,5,8};PlayerPhysicsState s;
 setPlayerFlying(s,true);auto step=advancePlayerPhysics(w,b,s,{0,10,0},false,.1);assert(step.status==PlayerPhysicsStatus::Completed&&std::abs(b.feet[1]-6)<1e-9&&!s.grounded&&s.verticalVelocity==0);
 for(int i=0;i<15;++i)assert(advancePlayerPhysics(w,b,s,{},false,.1).status==PlayerPhysicsStatus::Completed);
 assert(std::abs(b.feet[1]-6)<1e-9);
 assert(setBlock(w,8,9,8,BlockType::Stone));auto before=b.feet[1];assert(advancePlayerPhysics(w,b,s,{0,10,0},false,.1).status==PlayerPhysicsStatus::Completed);assert(b.feet[1]>=before&&b.feet[1]+b.height<=8.5);
 before=b.feet[1];setPlayerFlying(s,false);assert(!s.flying&&!s.history.valid&&s.verticalVelocity==0);assert(advancePlayerPhysics(w,b,s,{},false,.1).status==PlayerPhysicsStatus::Completed&&b.feet[1]<before);
 PlayerBody fall;fall.feet={16,0,16};PlayerPhysicsState f;f.verticalVelocity=-30;
 assert(advancePlayerPhysics(w,fall,f,{},false,.1).status==PlayerPhysicsStatus::Completed);assert(f.verticalVelocity==-30&&f.support==GroundSupport::Unknown&&!f.grounded);
 TerrainStream stream(terrainPreset(TerrainProfile::Geology,1337));stream.center={0,4,0};PlayerBody high;high.feet={0,159,0};auto predicted=terrainLookaheadPlayer(stream,high,{0,-30,0});assert(predicted.feet[1]<high.feet[1]&&predicted.feet[1]>=127.5);assert(high.feet[1]==159);
 return 0;
}
const bool registered=test_harness::add("flight_gesture_collision_and_stream_prediction",flightTest);
}
