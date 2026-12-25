// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/PlayerView.hpp"
#include "player/BlockEditing.hpp"
#include "world/World.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
namespace voxel_tests::view {
#ifdef NDEBUG
#error "View tests require active assertions"
#endif

namespace {
bool near(double a,double b) {return std::abs(a-b)<1e-11;}
bool sameBody(const PlayerBody& a,const PlayerBody& b) {
    return a.feet==b.feet&&a.width==b.width&&a.height==b.height&&a.eyeHeight==b.eyeHeight;
}
void known(World& world) {
    for(int z:{-1,0})for(int x:{-1,0})assert(ensureRegion(world,{x,0,z}));
    world.changes.chunks.clear();
}
void history(PlayerPhysicsState& state,const PlayerBody& previous,const PlayerBody& current,double alpha=0.0) {
    state.history={previous,current,true};state.accumulator=alpha*PlayerPhysicsTick;
}
void readyFree(const World& world,const PlayerView& view) {
    assert(view.status==PlayerViewStatus::Ready);Aabb box;
    assert(playerBounds(view.body,box)&&queryWorldBox(world,box).status==CollisionStatus::Clear);
    CollisionVector eye;assert(playerEyePosition(view.body,eye)&&eye==view.eye);
}

void adjacentTicksAndZeroFrames() {
    World world;known(world);PlayerBody player;player.feet={2,8,2};PlayerPhysicsState state;
    assert(samplePlayerView(world,player,state).mode==PlayerViewMode::HistoryReset);
    PlayerBody atTwo=player;PlayerPhysicsState twoState;
    assert(advancePlayerPhysics(world,atTwo,twoState,{3,0,0},false,2*PlayerPhysicsTick).ticks==2);
    const auto step=advancePlayerPhysics(world,player,state,{3,0,0},false,3.5*PlayerPhysicsTick);
    assert(step.ticks==3&&state.history.valid);
    assert(sameBody(state.history.previous,atTwo)&&sameBody(state.history.current,player));
    auto view=samplePlayerView(world,player,state);readyFree(world,view);
    assert(view.mode==PlayerViewMode::Interpolated&&near(view.alpha,0.5));
    for(int axis=0;axis<3;++axis)assert(near(view.body.feet[axis],(atTwo.feet[axis]+player.feet[axis])*0.5));
    const auto physical=player;const auto previous=state.history.previous;
    assert(advancePlayerPhysics(world,player,state,{},false,PlayerPhysicsTick/4).ticks==0);
    view=samplePlayerView(world,player,state);assert(near(view.alpha,0.75));
    assert(sameBody(player,physical)&&sameBody(state.history.previous,previous));
    assert(advancePlayerPhysics(world,player,state,{},false,PlayerPhysicsTick/4).ticks==1);
    assert(sameBody(state.history.previous,physical)&&sameBody(state.history.current,player));
    assert(world.changes.chunks.empty());
}

void interpolationAndDiscontinuities() {
    World world;known(world);PlayerBody current;current.feet={2.025,4,2};
    PlayerBody previous=current;previous.feet[0]=2;PlayerPhysicsState state;
    for(double alpha:{0.0,0.25,0.5,0.75,0.999}) {
        history(state,previous,current,alpha);
        const auto view=samplePlayerView(world,current,state);readyFree(world,view);
        assert(view.mode==PlayerViewMode::Interpolated&&near(view.alpha,alpha));
        assert(near(view.body.feet[0],2+0.025*alpha));
        assert(sameBody(current,state.history.current)); // Sampling never writes either pose
    }
    auto disabled=samplePlayerView(world,current,state,false);
    assert(disabled.mode==PlayerViewMode::Disabled&&disabled.alpha==1&&sameBody(disabled.body,current));
    invalidatePlayerHistory(state);
    assert(samplePlayerView(world,current,state).mode==PlayerViewMode::HistoryReset);
    history(state,previous,current,0.5);state.verticalVelocity=-2;
    pausePlayerPhysics(state);assert(!state.history.valid&&state.verticalVelocity==-2&&state.accumulator==0);
    assert(sameBody(samplePlayerView(world,current,state).body,current));
    history(state,previous,current,0.5);PlayerBody teleported=current;teleported.feet[0]+=2;
    auto mismatch=samplePlayerView(world,teleported,state);
    assert(mismatch.mode==PlayerViewMode::HistoryMismatch&&sameBody(mismatch.body,teleported));
    state.history.previous.height=2.0;
    assert(samplePlayerView(world,current,state).mode==PlayerViewMode::HistoryMismatch);
    history(state,previous,current);state.history.previous.feet[0]-=1;
    assert(samplePlayerView(world,current,state).mode==PlayerViewMode::HistoryMismatch);
    state.history.previous.feet[0]=std::numeric_limits<double>::quiet_NaN();
    assert(samplePlayerView(world,current,state).mode==PlayerViewMode::HistoryMismatch);
    state.accumulator=PlayerPhysicsTick;
    assert(samplePlayerView(world,current,state).status==PlayerViewStatus::InvalidTiming);
    state.accumulator=std::numeric_limits<double>::quiet_NaN();
    assert(samplePlayerView(world,current,state).status==PlayerViewStatus::InvalidTiming);
    PlayerBody invalid=current;invalid.width=0;
    assert(samplePlayerView(world,invalid,{}).status==PlayerViewStatus::InvalidBody);
}

void obstructedPathsAndBudgets() {
    World world;known(world);assert(setBlock(world,1,2,1,BlockType::Dirt));
    PlayerBody previous;previous.feet={0.195,1.5,0.211};
    PlayerBody current=previous;current.feet={0.211,1.5,0.195};PlayerPhysicsState state;
    history(state,previous,current,0.5);
    Aabb a,b;assert(playerBounds(previous,a)&&playerBounds(current,b));
    assert(queryWorldBox(world,a).status==CollisionStatus::Clear&&queryWorldBox(world,b).status==CollisionStatus::Clear);
    PlayerBody naive=current;naive.feet[0]=naive.feet[2]=0.203;
    assert(playerBounds(naive,a)&&queryWorldBox(world,a).status==CollisionStatus::Solid);
    const auto safe=samplePlayerView(world,current,state);readyFree(world,safe);
    assert(safe.mode==PlayerViewMode::BlockedHistory&&sameBody(safe.body,current)&&safe.alpha==1);
    assert(safe.safety.status==CollisionStatus::Solid);

    World unknown;assert(ensureRegion(unknown,{0,0,0}));assert(ensureRegion(unknown,{-1,0,0}));
    assert(ensureRegion(unknown,{0,0,-1}));
    previous.feet={-0.21,1.5,-0.19};current.feet={-0.19,1.5,-0.21};history(state,previous,current,0.5);
    const auto boundary=samplePlayerView(unknown,current,state);readyFree(unknown,boundary);
    assert(boundary.mode==PlayerViewMode::BlockedHistory&&boundary.safety.status==CollisionStatus::RegionMissing);
    assert(countRegions(unknown)==3);

    // A block introduced after the tick can invalidate the old body without occupying the current one
    World edited;known(edited);previous.feet={0.22,1.5,0};current.feet={0.195,1.5,0};history(state,previous,current);
    assert(setBlock(edited,1,2,0,BlockType::Dirt));const auto pending=edited.changes.chunks;
    assert(samplePlayerView(edited,current,state).mode==PlayerViewMode::BlockedHistory);
    const auto limited=samplePlayerView(edited,current,state,true,1);
    assert(limited.status==PlayerViewStatus::CurrentUnavailable&&limited.safety.status==CollisionStatus::CellLimit);
    assert(limited.queriedCells==0&&edited.changes.chunks==pending);
    assert(setBlock(edited,0,2,0,BlockType::Dirt));
    assert(samplePlayerView(edited,current,state).status==PlayerViewStatus::CurrentUnavailable);
}

void visualRayAndFreshEdits() {
    World world;known(world);assert(setBlock(world,4,3,1,BlockType::Dirt));assert(setBlock(world,4,4,1,BlockType::Grass));
    PlayerBody current;current.feet={1,1.65,1};PlayerBody previous=current;previous.feet[1]=1.90;
    PlayerPhysicsState state;history(state,previous,current);
    const auto view=samplePlayerView(world,current,state);readyFree(world,view);
    CollisionVector physicalEye;assert(playerEyePosition(current,physicalEye));
    const auto visualHit=castBlockRay(world,view.eye,{1,0,0},6);
    const auto physicalHit=castBlockRay(world,physicalEye,{1,0,0},6);
    assert(visualHit.status==RaycastStatus::Hit&&visualHit.block.y==4);
    assert(physicalHit.status==RaycastStatus::Hit&&physicalHit.block.y==3);
    const auto saved=current;const auto visualOrigin=view.eye;
    const auto edit=applyPlayerViewEdit(world,current,state,true,EditAction::Break,{1,0,0});
    assert(edit.status==EditStatus::Applied&&samePosition(edit.position,visualHit.block));
    assert(getBlock(world,4,3,1)==BlockType::Dirt&&getBlock(world,4,4,1)==BlockType::Air);
    assert(sameBody(current,saved)&&view.eye==visualOrigin);
    const auto after=castBlockRay(world,view.eye,{1,0,0},6);
    assert(after.status==RaycastStatus::NoHit); // Same frame origin; refreshed data after the break
    const auto direct=applyPlayerViewEdit(world,current,state,false,EditAction::Break,{1,0,0});
    assert(direct.status==EditStatus::Applied&&direct.position.y==3);
}

void placementGuards() {
    for(int scenario=0;scenario<3;++scenario) {
        World world;known(world);assert(setBlock(world,1,1,1,BlockType::Dirt));
        PlayerBody current;current.feet={1,0.5,scenario==0?2.79:2.815};
        PlayerBody previous=current;previous.feet[2]=scenario==0?2.815:(scenario==1?2.79:2.8);
        PlayerPhysicsState state;history(state,previous,current);
        const auto view=samplePlayerView(world,current,state);readyFree(world,view);
        const RayVector direction{0,1-view.eye[1],1-view.eye[2]};
        const auto pending=world.changes.chunks;
        const auto edit=applyPlayerViewEdit(world,current,state,true,EditAction::Place,direction);
        if(scenario<2) {
            assert(edit.status==(scenario==0?EditStatus::PlayerOverlap:EditStatus::ViewOverlap));
            assert(countBlocks(world)==1&&world.changes.chunks==pending);
        } else {
            assert(edit.status==EditStatus::Applied&&getBlock(world,1,1,2)==BlockType::Grass);
            readyFree(world,view);Aabb box;assert(playerBounds(current,box));
            assert(queryWorldBox(world,box).status==CollisionStatus::Clear);
        }
    }
    World world;known(world);PlayerBody player;player.feet={1,4,1};PlayerPhysicsState bad;
    bad.accumulator=PlayerPhysicsTick;
    assert(applyPlayerViewEdit(world,player,bad,true,EditAction::Break,{1,0,0}).status==EditStatus::InvalidPlayerView);
    assert(applyPlayerViewEdit(world,player,bad,true,EditAction::None,{}).status==EditStatus::NoAction);
    player.width=0;
    assert(applyPlayerViewEdit(world,player,{},true,EditAction::Place,{1,0,0}).status==EditStatus::InvalidPlayerBody);
}

void samplingPreservesPhysics() {
    World world;known(world);PlayerBody withView,withoutView;withView.feet=withoutView.feet={1,10,1};
    PlayerPhysicsState a,b;
    for(int frame=0;frame<144;++frame) {
        const auto ar=advancePlayerPhysics(world,withView,a,{1,0,0},false,1.0/144);
        const auto br=advancePlayerPhysics(world,withoutView,b,{1,0,0},false,1.0/144);
        assert(ar.status==PlayerPhysicsStatus::Completed&&br.status==PlayerPhysicsStatus::Completed);
        readyFree(world,samplePlayerView(world,withView,a));
        assert(sameBody(withView,withoutView)&&a.verticalVelocity==b.verticalVelocity&&a.accumulator==b.accumulator);
    }
    assert(world.changes.chunks.empty());
    // A failed later tick must retain the previously committed history too
    PlayerBody rollback;rollback.feet={0.17,7,1};PlayerPhysicsState committed;
    history(committed,rollback,rollback);
    const auto savedHistory=committed.history;
    const auto failed=advancePlayerPhysics(world,rollback,committed,{3,0,0},false,0.1,3);
    assert(failed.status==PlayerPhysicsStatus::MovementFailed&&failed.ticks>0);
    assert(committed.history.valid&&sameBody(committed.history.previous,savedHistory.previous)
        &&sameBody(committed.history.current,savedHistory.current));
}
} // namespace

int run() {
    adjacentTicksAndZeroFrames();interpolationAndDiscontinuities();obstructedPathsAndBudgets();
    visualRayAndFreshEdits();placementGuards();samplingPreservesPhysics();
    std::cout<<"View tests passed; adjacent ticks, alpha, safe fallback, visual rays, dual placement guards and unchanged physics"<<'\n';
return 0;
}
const bool registered=test_harness::add("view",run);
}
