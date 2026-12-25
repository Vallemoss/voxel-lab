// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/PlayerMovement.hpp"
#include "world/World.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <algorithm>
#include <random>
#include <vector>
namespace voxel_tests::movement {
#ifdef NDEBUG
#error "Movement tests require active assertions"
#endif

namespace {
bool near(double a, double b) { return std::abs(a-b) < 1e-9; }
void known(World& world, GridPosition cell) { assert(ensureRegion(world, splitChunkPosition(splitBlockPosition(cell).chunk).region)); }
void put(World& world, GridPosition cell) { known(world,cell);assert(setBlock(world,cell.x,cell.y,cell.z,BlockType::Dirt)); }
void freeBody(const World& world,const PlayerBody& player) {
    Aabb box;assert(playerBounds(player,box));assert(queryWorldBox(world,box).status==CollisionStatus::Clear);
}

void axisSweeps() {
    for(int axis=0;axis<3;++axis)for(int sign:{-1,1}) {
        World world;known(world,{1,1,1});
        Aabb box{{0.75,0.75,0.75},{1.25,1.25,1.25}};
        if(sign<0) {
            for(int a=0;a<3;++a){box.min[a]+=5;box.max[a]+=5;}
        }
        const int start=sign>0?1:6;
        int p[3]={start,start,start};p[axis]+=sign*2;put(world,{p[0],p[1],p[2]});
        const auto nearest=GridPosition{p[0],p[1],p[2]};
        p[axis]+=sign*2;put(world,{p[0],p[1],p[2]});
        const auto pending=world.changes.chunks;
        const auto sweep=sweepWorldAxis(world,box,axis,sign*6.0);
        assert(sweep.collision.status==CollisionStatus::Solid);
        assert(near(sweep.distance,sign*1.25));
        assert(samePosition(sweep.collision.block,nearest));
        assert(world.changes.chunks==pending && countBlocks(world)==2);
        Aabb atContact=box;
        atContact.min[axis]+=sweep.distance;atContact.max[axis]+=sweep.distance;
        assert(queryWorldBox(world,atContact).status==CollisionStatus::Clear);
        const auto into=sweepWorldAxis(world,atContact,axis,sign*0.1);
        assert(into.collision.status==CollisionStatus::Solid && into.distance==0);
        const auto away=sweepWorldAxis(world,atContact,axis,-sign*0.1);
        assert(away.collision.status==CollisionStatus::Clear && near(away.distance,-sign*0.1));
    }
    World world;known(world,{1,1,1});
    const Aabb box{{0.75,0.75,0.75},{1.25,1.25,1.25}};
    assert(sweepWorldAxis(world,box,3,1).collision.status==CollisionStatus::InvalidMotion);
    assert(sweepWorldAxis(world,box,0,std::numeric_limits<double>::infinity()).collision.status==CollisionStatus::InvalidMotion);
    assert(sweepWorldAxis(world,box,0,5,1).collision.status==CollisionStatus::CellLimit);
    const auto huge=sweepWorldAxis(world,box,0,1e30);
    assert(huge.collision.status==CollisionStatus::CoordinateOutOfRange && huge.collision.queriedCells==0);
    put(world,{65,1,1});
    const auto unknownFirst=sweepWorldAxis(world,box,0,70);
    assert(unknownFirst.collision.status==CollisionStatus::RegionMissing && near(unknownFirst.distance,30.25));
}

void movementAndSliding() {
    World world;known(world,{1,1,1});
    PlayerBody player;player.feet={1,1,1};
    auto result=movePlayer(world,player,{0.3,0.2,-0.1});
    assert(result.status==PlayerMoveStatus::Completed && near(player.feet[0],1.3) && near(player.feet[1],1.2));
    assert(!result.blocked[0] && !result.blocked[1] && !result.blocked[2]);freeBody(world,player);
    for(int y=0;y<5;++y)for(int z=0;z<7;++z)put(world,{3,y,z});
    player.feet={1,1,1};
    const auto pending=world.changes.chunks;
    result=movePlayer(world,player,{4,0,2});
    assert(result.status==PlayerMoveStatus::Completed && result.blocked[0]);
    assert(near(player.feet[0],2.2) && near(player.feet[2],3));freeBody(world,player);
    for(int repeat=0;repeat<200;++repeat) {
        result=movePlayer(world,player,{0.1,0,0});
        assert(result.status==PlayerMoveStatus::Completed && result.blocked[0]);freeBody(world,player);
    }
    assert(near(player.feet[0],2.2) && world.changes.chunks==pending);
    // A large request ends beyond the wall; checking only its endpoint would miss the wall
    player.feet={1,1,1};result=movePlayer(world,player,{10,0,0});
    assert(result.status==PlayerMoveStatus::Completed && near(player.feet[0],2.2));freeBody(world,player);
    PlayerBody slow;slow.feet={1,1,1};
    for(int frame=0;frame<100;++frame)assert(movePlayer(world,slow,{0.1,0,0}).status==PlayerMoveStatus::Completed);
    assert(near(slow.feet[0],player.feet[0]));
}

void floorCeilingUnknownAndBorders() {
    World world;put(world,{1,0,1});put(world,{1,4,1});
    PlayerBody player;player.feet={1,0.5,1};
    auto result=movePlayer(world,player,{0,-3,0});
    assert(result.status==PlayerMoveStatus::Completed && result.blocked[1] && near(player.feet[1],0.5));
    result=movePlayer(world,player,{0,3,0});
    assert(result.status==PlayerMoveStatus::Completed && result.blocked[1] && near(player.feet[1],1.7));freeBody(world,player);
    World finite;known(finite,{1,1,1});player.feet={1,1,1};
    result=movePlayer(finite,player,{-4,0,0});
    assert(result.status==PlayerMoveStatus::Completed && result.blocked[0]);
    assert(near(player.feet[0],-0.2) && result.lastCollision.status==CollisionStatus::RegionMissing);
    freeBody(finite,player);assert(countRegions(finite)==1);
    for(int axis=0;axis<3;++axis)for(int boundary:{-32,-16,0,16,32}) {
        World border;
        CollisionVector eye{1,3,1};eye[axis]=boundary+0.8;
        PlayerBody traveler;assert(setPlayerEyePosition(traveler,eye));
        Aabb body;assert(playerBounds(traveler,body));
        // Make all starting/swept corner regions explicit; no automatic insertion by movement
        for(int x:{boundary-3,boundary+3})for(int y:{-1,4})for(int z:{-1,4}) {
            int p[3]={1,1,1};p[axis]=x;
            if(axis!=1)p[1]=y;
            if(axis!=2)p[2]=z;
            known(border,{p[0],p[1],p[2]});
        }
        CollisionVector delta{};delta[axis]=-2;
        const auto count=countRegions(border);result=movePlayer(border,traveler,delta);
        assert(result.status==PlayerMoveStatus::Completed);freeBody(border,traveler);
        assert(near(result.applied[axis],-2) && countRegions(border)==count);
    }
}

void errorsAndSpawn() {
    World world;known(world,{1,1,1});
    PlayerBody player;player.feet={1,1,1};const auto start=player.feet;
    assert(movePlayer(world,player,{17,0,0}).status==PlayerMoveStatus::InvalidInput && player.feet==start);
    assert(movePlayer(world,player,{0,std::numeric_limits<double>::quiet_NaN(),0}).status==PlayerMoveStatus::InvalidInput);
    assert(movePlayer(world,player,{},0).status==PlayerMoveStatus::QueryFailed && player.feet==start);
    put(world,{1,1,1});
    assert(movePlayer(world,player,{1,0,0}).status==PlayerMoveStatus::InitialBlocked && player.feet==start);
    assert(tryPlacePlayerAtEye(world,player,{1,2.62,1}).status==CollisionStatus::Solid && player.feet==start);
    assert(tryPlacePlayerAtEye(world,player,{4,4,4}).status==CollisionStatus::Clear);
    assert(near(player.feet[1],2.38));freeBody(world,player);
    const auto valid=player.feet;
    assert(tryPlacePlayerAtEye(world,player,{-100,4,4}).status==CollisionStatus::RegionMissing && player.feet==valid);
    // A later-axis budget failure rolls back the earlier accepted X movement too
    PlayerBody small;small.width=0.1;small.height=0.1;small.eyeHeight=0.05;small.feet={4,1.3,4};
    const auto original=small.feet;auto result=movePlayer(world,small,{0.1,0.3,0},1);
    assert(result.status==PlayerMoveStatus::QueryFailed && small.feet==original);
}

void independentSweepOracle() {
    World world;
    for(int x:{-1,0})for(int y:{-1,0})for(int z:{-1,0})assert(ensureRegion(world,{x,y,z}));
    std::vector<GridPosition> solids;
    for(int x=-4;x<=4;x+=2)for(int y=-4;y<=4;y+=2)for(int z=-4;z<=4;z+=2) {
        solids.push_back({x,y,z});assert(setBlock(world,x,y,z,BlockType::Dirt));
    }
    std::mt19937 random(323);
    std::uniform_real_distribution<double> center(-6,6),extent(0.1,0.4),travel(-8,8);
    for(int sample=0;sample<500;++sample) {
        Aabb box;
        for(int axis=0;axis<3;++axis){const double c=center(random),e=extent(random);box.min[axis]=c-e;box.max[axis]=c+e;}
        const int axis=sample%3;const double requested=travel(random);
        double expected=std::abs(requested);bool hit=false;
        for(const auto cell:solids) {
            const double p[3]={static_cast<double>(cell.x),static_cast<double>(cell.y),static_cast<double>(cell.z)};
            bool orthogonal=true;
            for(int dim=0;dim<3;++dim)if(dim!=axis)
                if(std::max(box.min[dim],p[dim]-0.5)>=std::min(box.max[dim],p[dim]+0.5))orthogonal=false;
            if(!orthogonal)continue;
            const double lo=p[axis]-0.5,hi=p[axis]+0.5;
            double gap=0;
            if(hi<=box.min[axis]){if(requested>0)continue;gap=box.min[axis]-hi;}
            else if(lo>=box.max[axis]){if(requested<0)continue;gap=lo-box.max[axis];}
            if(gap<expected){expected=gap;hit=true;}
        }
        const auto swept=sweepWorldAxis(world,box,axis,requested);
        assert(swept.collision.status==(hit?CollisionStatus::Solid:CollisionStatus::Clear));
        assert(near(swept.distance,requested>0?expected:-expected));
    }
    PlayerBody traveler;traveler.feet={-6,6,-6};
    std::uniform_real_distribution<double> small(-0.6,0.6);
    for(int sample=0;sample<1000;++sample) {
        const auto moved=movePlayer(world,traveler,{small(random),small(random),small(random)});
        assert(moved.status==PlayerMoveStatus::Completed);freeBody(world,traveler);
    }
    // A unit-wide body contacts the wall at feet X=0: face anchoring must remain stable
    World contact;known(contact,{-1,1,1});put(contact,{1,1,1});
    PlayerBody wide;wide.width=1;wide.feet={-0.17,1,1};
    for(int repeat=0;repeat<100;++repeat) {
        assert(movePlayer(contact,wide,{0.13,0,0}).status==PlayerMoveStatus::Completed);freeBody(contact,wide);
    }
    assert(near(wide.feet[0],0));
}
} // namespace

int run() {
    axisSweeps();movementAndSliding();floorCeilingUnknownAndBorders();errorsAndSpawn();independentSweepOracle();
    std::cout << "Movement tests passed; swept paths, contact, sliding, unknown data, budgets and safe spawn" << '\n';
return 0;
}
const bool registered=test_harness::add("movement",run);
}
