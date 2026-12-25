// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/PlayerPhysics.hpp"
#include "world/World.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
namespace voxel_tests::physics {
#ifdef NDEBUG
#error "Physics tests require active assertions"
#endif

namespace {
bool near(double a, double b) { return std::abs(a - b) < 1e-9; }
void floorWorld(World& world) {
    for (int z : {-1, 0}) for (int x : {-1, 0}) assert(ensureRegion(world, {x, 0, z}));
    for (int z = -8; z <= 8; ++z) for (int x = -8; x <= 8; ++x)
        assert(setBlock(world, x, 4, z, BlockType::Grass));
    world.changes.chunks.clear();
}
void freeBody(const World& world, const PlayerBody& body) {
    Aabb box;assert(playerBounds(body,box));assert(queryWorldBox(world,box).status==CollisionStatus::Clear);
}
PlayerPhysicsResult frame(const World& world, PlayerBody& body, PlayerPhysicsState& state,
                          CollisionVector velocity = {}, bool jump = false, double dt = PlayerPhysicsTick) {
    const auto r=advancePlayerPhysics(world,body,state,velocity,jump,dt);
    assert(r.status==PlayerPhysicsStatus::Completed);freeBody(world,body);return r;
}

void fallAndRest() {
    World world;floorWorld(world);PlayerBody body;body.feet={1,9,1};PlayerPhysicsState state;
    for(int i=0;i<240;++i)frame(world,body,state);
    assert(near(body.feet[1],4.5)&&state.grounded&&state.support==GroundSupport::Solid);
    assert(state.verticalVelocity==0.0);
    const auto feet=body.feet;
    for(int i=0;i<1000;++i)frame(world,body,state);
    assert(body.feet==feet&&state.grounded&&world.changes.chunks.empty());
}

void jumpAndCeiling() {
    World world;floorWorld(world);PlayerBody body;body.feet={1,4.5,1};PlayerPhysicsState state;
    frame(world,body,state);assert(state.grounded);
    const auto jump=frame(world,body,state,{},true);
    assert(jump.jumped&&!state.grounded&&state.verticalVelocity>0.0);
    double apex=body.feet[1];bool landed=false;
    for(int i=0;i<120;++i) {
        const auto r=frame(world,body,state);
        assert(!r.jumped);apex=std::max(apex,body.feet[1]);landed=landed||state.grounded;
    }
    assert(apex-4.5>1.15&&apex-4.5<1.23&&landed&&state.grounded);
    frame(world,body,state,{},true);assert(state.verticalVelocity>0.0); // New press permits a new jump
    assert(!frame(world,body,state,{},true).jumped); // Press in the air is consumed, never double-jumps
    for(int i=0;i<120;++i)assert(!frame(world,body,state).jumped);
    assert(state.grounded);
    assert(setBlock(world,1,7,1,BlockType::Dirt)); // Ceiling bottom 6.5, resting head 6.3
    frame(world,body,state,{},true);
    bool headContact=false;
    for(int i=0;i<30;++i) {
        const auto r=frame(world,body,state);
        if(r.motion.blocked[1]&&!state.grounded) {
            headContact=true;assert(state.verticalVelocity<=0.0);
        }
        assert(body.feet[1]+body.height<=6.5+1e-12);
    }
    assert(headContact);
}

void supportChangesAndUnknown() {
    World world;floorWorld(world);PlayerBody body;body.feet={1,4.5,1};PlayerPhysicsState state;
    frame(world,body,state);assert(state.grounded);
    assert(setBlock(world,1,4,1,BlockType::Air));
    assert(!frame(world,body,state,{},true).jumped);
    assert(!state.grounded&&body.feet[1]<4.5);
    // A wall touching the side is not ground
    PlayerBody side;side.feet={2.2,7,1};PlayerPhysicsState falling;
    assert(setBlock(world,3,7,1,BlockType::Dirt));
    frame(world,side,falling);assert(!falling.grounded&&falling.verticalVelocity<0);
    // No floor below this point: missing region at Y<0 is a barrier, not a jump surface
    PlayerBody unknown;unknown.feet={14,2,14};PlayerPhysicsState air;
    for(int i=0;i<180;++i)frame(world,unknown,air);
    assert(near(unknown.feet[1],-0.5)&&!air.grounded&&air.support==GroundSupport::Unknown);
    assert(!frame(world,unknown,air,{},true).jumped);
    // Remove support by moving beyond a finite floor edge
    PlayerBody edge;edge.feet={8,4.5,0};PlayerPhysicsState walking;
    for(int i=0;i<70;++i)frame(world,edge,walking,{PlayerWalkSpeed,0,0});
    assert(edge.feet[0]>9.0&&!walking.grounded&&edge.feet[1]<4.5);
}

void fixedTimeAndPause() {
    World world;floorWorld(world);
    PlayerBody at30,at60,at144;at30.feet=at60.feet=at144.feet={-2,4.5,-2};
    PlayerPhysicsState a,b,c;std::size_t ta=0,tb=0,tc=0;
    for(int i=0;i<30;++i)ta+=frame(world,at30,a,{3,0,0},i==0,1.0/30).ticks;
    for(int i=0;i<60;++i)tb+=frame(world,at60,b,{3,0,0},i==0,1.0/60).ticks;
    for(int i=0;i<144;++i)tc+=frame(world,at144,c,{3,0,0},i==0,1.0/144).ticks;
    assert(ta==120&&tb==120&&tc==120);
    assert(at30.feet==at60.feet&&at30.feet==at144.feet);
    assert(a.verticalVelocity==b.verticalVelocity&&b.verticalVelocity==c.verticalVelocity);
    // A new press survives a render frame with no physics tick
    PlayerBody queued;queued.feet={1,4.5,1};PlayerPhysicsState pending;
    const auto before=queued.feet;
    assert(frame(world,queued,pending,{},true,PlayerPhysicsTick/4).ticks==0);
    assert(pending.jumpPending&&queued.feet==before);
    assert(frame(world,queued,pending,{},false,PlayerPhysicsTick*3/4).jumped);
    pending.jumpPending=true;pending.accumulator=PlayerPhysicsTick/4;
    const double velocity=pending.verticalVelocity;pausePlayerPhysics(pending);
    assert(!pending.jumpPending&&pending.accumulator==0&&pending.verticalVelocity==velocity);
    assert(frame(world,queued,pending,{},false,0).ticks==0&&pending.verticalVelocity==velocity);
    const auto capped=frame(world,queued,pending,{},false,2.0);
    assert(capped.ticks==12&&near(capped.discardedSeconds,1.9)&&pending.accumulator<PlayerPhysicsTick);
    // Terminal speed is reached safely without crossing an intervening floor
    PlayerBody fast;fast.feet={1,24,1};PlayerPhysicsState terminal;terminal.verticalVelocity=-30;
    for(int i=0;i<100;++i){frame(world,fast,terminal);assert(terminal.verticalVelocity>=-30);}
    assert(terminal.grounded&&near(fast.feet[1],4.5));
}

void invalidAndRollback() {
    World world;floorWorld(world);PlayerBody body;body.feet={1,7,1};PlayerPhysicsState state;
    const auto original=body.feet;
    for(double dt:{-1.0,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        assert(advancePlayerPhysics(world,body,state,{},true,dt).status==PlayerPhysicsStatus::InvalidInput);
        assert(body.feet==original&&state.accumulator==0&&!state.jumpPending);
    }
    assert(advancePlayerPhysics(world,body,state,{0,1,0},false,0.01).status==PlayerPhysicsStatus::InvalidInput);
    assert(advancePlayerPhysics(world,body,state,{PlayerSprintSpeed+1,0,0},false,0.01).status==PlayerPhysicsStatus::InvalidInput);
    const auto fail=advancePlayerPhysics(world,body,state,{1,0,0},true,0.1,1);
    assert(fail.status!=PlayerPhysicsStatus::Completed&&body.feet==original&&state.accumulator==0);
    assert(state.verticalVelocity==0&&!state.jumpPending&&world.changes.chunks.empty());
    // A later tick exhausts the budget after an earlier tick moved: roll back the whole frame
    PlayerBody late;late.feet={0.17,7,1};PlayerPhysicsState staged;
    const auto lateFeet=late.feet;
    const auto rolledBack=advancePlayerPhysics(world,late,staged,{3,0,0},false,0.1,3);
    assert(rolledBack.status==PlayerPhysicsStatus::MovementFailed&&rolledBack.ticks>0);
    assert(rolledBack.motion.applied==CollisionVector{}&&late.feet==lateFeet);
    assert(staged.accumulator==0&&staged.verticalVelocity==0&&!staged.grounded);
    assert(setBlock(world,1,7,1,BlockType::Dirt));
    assert(advancePlayerPhysics(world,body,state,{},false,0).motion.status==PlayerMoveStatus::InitialBlocked);
    assert(body.feet==original&&state.accumulator==0);
}
} // namespace

int run() {
    fallAndRest();jumpAndCeiling();supportChangesAndUnknown();fixedTimeAndPause();invalidAndRollback();
    std::cout<<"Physics tests passed; fixed ticks, gravity, solid-only support, jump edges, ceiling, pause and rollback"<<'\n';
return 0;
}
const bool registered=test_harness::add("physics",run);
}
