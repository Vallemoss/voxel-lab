// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/Raycast.hpp"
#include "render/SceneSpace.hpp"
#include "world/World.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <vector>
#include <algorithm>
namespace voxel_tests::raycast {
#ifdef NDEBUG
#error "Raycast tests require active assertions"
#endif

namespace {

void knownArea(World& world) {
    for(int y : {-1,0})for(int z : {-1,0})for(int x : {-1,0}) assert(ensureRegion(world,{x,y,z}));
}
void place(World& world,GridPosition p,BlockType type=BlockType::Grass) {
    assert(ensureRegion(world,splitChunkPosition(splitBlockPosition(p).chunk).region));
    assert(setBlock(world,p.x,p.y,p.z,type));
}
bool close(double a,double b) {return std::abs(a-b)<1e-8;}
void expectHit(const RaycastResult& hit,GridPosition block,double distance,GridPosition normal) {
    assert(hit.status==RaycastStatus::Hit && samePosition(hit.block,block));
    assert(close(hit.distance,distance) && samePosition(hit.normal,normal));
}
void testAxesReachAndNormalization() {
    World world;knownArea(world);place(world,{0,0,0},BlockType::Dirt);
    for(int axis=0;axis<3;++axis)for(int sign : {-1,1}) {
        RayVector origin{},direction{};origin[axis]=3*sign;direction[axis]=-sign;
        GridPosition normal;int* n=axis==0?&normal.x:(axis==1?&normal.y:&normal.z);*n=sign;
        const auto hit=castBlockRay(world,origin,direction,2.5);
        expectHit(hit,{0,0,0},2.5,normal);assert(hit.type==BlockType::Dirt && !hit.startedInBlock);
        assert(castBlockRay(world,origin,direction,2.499999).status==RaycastStatus::NoHit);
        direction[axis]*=100;expectHit(castBlockRay(world,origin,direction,3),{0,0,0},2.5,normal);
    }
    expectHit(castBlockRay(world,{0,0,0},{1,0,0},0),{0,0,0},0,{0,0,0});
    assert(castBlockRay(world,{0,0,0},{1,0,0},0).startedInBlock);
    expectHit(castBlockRay(world,{-0.49,0,0},{1,0,0},1),{0,0,0},0,{0,0,0});
    const double tiny=std::numeric_limits<double>::denorm_min(),huge=std::numeric_limits<double>::max();
    expectHit(castBlockRay(world,{-3,0,0},{tiny,0,0},3),{0,0,0},2.5,{-1,0,0});
    expectHit(castBlockRay(world,{-3,0,0},{huge,0,0},3),{0,0,0},2.5,{-1,0,0});
    const auto changes=world.changes.chunks;const auto count=countRegions(world);
    castBlockRay(world,{3,3,3},{-1,-1,-1},10);
    assert(world.changes.chunks==changes && countRegions(world)==count);
    assert(formatRaycastResult(castBlockRay(world,{-3,0,0},{1,0,0},3)).find("target 0,0,0 @2.50 | face -1,0,0")!=std::string::npos);
}
void testBoundariesAndTies() {
    World world;knownArea(world);place(world,{0,0,0},BlockType::Dirt);place(world,{1,0,0});
    expectHit(castBlockRay(world,{0.5,0,0},{-1,0,0},1),{0,0,0},0,{0,0,0});
    expectHit(castBlockRay(world,{0.5,0,0},{1,0,0},1),{1,0,0},0,{0,0,0});
    expectHit(castBlockRay(world,{0.5,0,0},{0,1,0},1),{1,0,0},0,{0,0,0});
    place(world,{0,0,0},BlockType::Air);place(world,{1,0,0},BlockType::Air);
    place(world,{-1,0,0});expectHit(castBlockRay(world,{0,0,0},{-1,0,0},1),{-1,0,0},0.5,{1,0,0});
    place(world,{-1,0,0},BlockType::Air);
    // Side cells only touched at the edge are skipped; diagonal cell has positive ray length
    place(world,{1,0,0});place(world,{0,1,0});
    assert(castBlockRay(world,{0,0,0},{1,1,0},2).status==RaycastStatus::NoHit);
    place(world,{1,1,0});expectHit(castBlockRay(world,{0,0,0},{1,1,0},2),{1,1,0},std::sqrt(0.5),{-1,0,0});
    place(world,{1,1,0},BlockType::Air);place(world,{1,1,1});
    expectHit(castBlockRay(world,{0,0,0},{1,1,1},2),{1,1,1},std::sqrt(0.75),{-1,0,0});
}
void testAvailabilityAndBorders() {
    World empty;assert(castBlockRay(empty,{0,0,0},{1,0,0},10).status==RaycastStatus::RegionMissing);
    for(int axis=0;axis<3;++axis)for(int sign : {-1,1}) {
        const int sizes[3]={RegionWidth,RegionHeight,RegionDepth};
        RayVector origin={1,1,1},direction{};GridPosition block={1,1,1};
        int* b=axis==0?&block.x:(axis==1?&block.y:&block.z);
        *b=sign*sizes[axis]*ChunkSize;origin[axis]=*b-2.0;direction[axis]=1;
        World world;place(world,block);
        const GridPosition start={static_cast<int>(origin[0]),static_cast<int>(origin[1]),static_cast<int>(origin[2])};
        assert(ensureRegion(world,splitChunkPosition(splitBlockPosition(start).chunk).region));
        GridPosition normal;int* n=axis==0?&normal.x:(axis==1?&normal.y:&normal.z);*n=-1;
        expectHit(castBlockRay(world,origin,direction,2),block,1.5,normal);
    }
    World world;assert(ensureRegion(world,{0,0,0}));
    const int firstMissing=RegionWidth*ChunkSize;
    const GridPosition target={firstMissing*2,1,1};place(world,target,BlockType::Dirt);
    const RayVector origin={static_cast<double>(firstMissing-1),1,1};
    auto hit=castBlockRay(world,origin,{1,0,0},firstMissing+2.0);
    assert(hit.status==RaycastStatus::RegionMissing && hit.block.x==firstMissing && close(hit.distance,0.5));
    assert(ensureRegion(world,{1,0,0}));
    expectHit(castBlockRay(world,origin,{1,0,0},firstMissing+2.0),target,firstMissing+0.5,{-1,0,0});
}
void testInvalidLimitsAndDomain() {
    World world;assert(ensureRegion(world,{0,0,0}));
    const double nan=std::numeric_limits<double>::quiet_NaN(),inf=std::numeric_limits<double>::infinity();
    for(const auto& direction:std::vector<RayVector>{{0,0,0},{nan,1,0},{inf,0,0}})
        assert(castBlockRay(world,{1,1,1},direction,2).status==RaycastStatus::InvalidRay);
    assert(castBlockRay(world,{nan,0,0},{1,0,0},2).status==RaycastStatus::InvalidRay);
    for(double reach : {-1.0,nan,inf}) assert(castBlockRay(world,{1,1,1},{1,0,0},reach).status==RaycastStatus::InvalidRay);
    assert(castBlockRay(world,{1,1,1},{1,0,0},2,0).status==RaycastStatus::InvalidRay);
    assert(castBlockRay(world,{1,1,1},{1,0,0},2,RaycastHardCellLimit+1).status==RaycastStatus::InvalidRay);
    assert(castBlockRay(world,{1,1,1},{1,0,0},5,2).status==RaycastStatus::TraversalLimit);
    assert(castBlockRay(world,{1,1,1},{1,0,0},0.1,1).status==RaycastStatus::NoHit);
    const int high=std::numeric_limits<int>::max(),low=std::numeric_limits<int>::min();
    World edge;place(edge,{high,1,1},BlockType::Air);
    assert(castBlockRay(edge,{static_cast<double>(high),1,1},{1,0,0},2).status==RaycastStatus::CoordinateOutOfRange);
    place(edge,{high,1,1},BlockType::Grass);
    place(edge,{low,1,1},BlockType::Air);
    assert(castBlockRay(edge,{static_cast<double>(low),1,1},{-1,0,0},2).status==RaycastStatus::CoordinateOutOfRange);
    expectHit(castBlockRay(edge,{static_cast<double>(high)+0.5,1,1},{-1,0,0},0),{high,1,1},0,{0,0,0});
}

void testFixtureUnderside() {
    World world;assert(initializeTestWorld(world));
    const auto origin=renderToWorldPoint({1,-2,1});
    const auto query=queryBlock(world,static_cast<int>(origin[0]),static_cast<int>(origin[1]),static_cast<int>(origin[2]));
    assert(query.status==BlockQueryStatus::Available && query.type==BlockType::Air);
    expectHit(castBlockRay(world,origin,{0,1,0},6),{1,TestSceneOrigin.y,1},1.5,{0,-1,0});
    assert(countRegions(world)==4); // No extra region storage was needed for known Air below
    const auto unknown=renderToWorldPoint({1,-10,1});
    assert(castBlockRay(world,unknown,{0,1,0},20).status==RaycastStatus::RegionMissing);

    // The old failure is a missing-region boundary, not a ray-angle limitation.
    World sparse;place(sparse,{1,0,1});
    assert(castBlockRay(sparse,{1,-2,1},{0,1,0},6).status==RaycastStatus::RegionMissing);
    assert(ensureRegion(sparse,{0,-1,0}));
    expectHit(castBlockRay(sparse,{1,-2,1},{0,1,0},6),{1,0,1},1.5,{0,-1,0});
}

void testSceneTranslation() {
    const RayVector offset={TestSceneOrigin.x+(TestSceneWidth-1)*0.5,static_cast<double>(TestSceneOrigin.y),TestSceneOrigin.z+(TestSceneDepth-1)*0.5};
    for(const RayVector point : std::vector<RayVector>{{0,0,0},{-7.25,8.5,0.25},{99,-2,1}}) {
        const auto world=renderToWorldPoint(point),back=worldToRenderPoint(world);
        for(int a=0;a<3;++a) {assert(close(world[a],point[a]+offset[a]));assert(close(back[a],point[a]));}
    }
}

// Independent slab intersection oracle for random rays away from exact edge cases
double boxDistance(const RayVector& origin,const RayVector& direction,GridPosition cell) {
    double enter=0,leave=12;
    const int center[3]={cell.x,cell.y,cell.z};
    for(int a=0;a<3;++a) {
        if(direction[a]==0) {if(origin[a]<center[a]-0.5||origin[a]>center[a]+0.5)return 100;continue;}
        double first=(center[a]-0.5-origin[a])/direction[a],last=(center[a]+0.5-origin[a])/direction[a];
        if(first>last)std::swap(first,last);
        enter=std::max(enter,first);leave=std::min(leave,last);
        if(enter>leave)return 100;
    }
    return enter;
}
void testIndependentOracle() {
    World world;knownArea(world);std::vector<GridPosition> blocks;
    std::mt19937 generator(320);std::uniform_int_distribution<int> cell(-5,5);
    for(int i=0;i<45;++i) {
        GridPosition p={cell(generator),cell(generator),cell(generator)};
        if(std::any_of(blocks.begin(),blocks.end(),[&](const auto& b){return samePosition(b,p);}))continue;
        blocks.push_back(p);place(world,p);
    }
    std::uniform_real_distribution<double> position(-7,7),component(-1,1);
    for(int i=0;i<500;++i) {
        RayVector origin={position(generator),position(generator),position(generator)},direction={component(generator),component(generator),component(generator)};
        const double length=std::hypot(direction[0],direction[1],direction[2]);
        RayVector unit=direction;for(double& v:unit)v/=length;
        double nearest=100;GridPosition expected;
        for(auto block:blocks) {const double d=boxDistance(origin,unit,block);if(d<nearest){nearest=d;expected=block;}}
        const auto actual=castBlockRay(world,origin,direction,12);
        if(nearest<=12) assert(actual.status==RaycastStatus::Hit && samePosition(actual.block,expected) && close(actual.distance,nearest));
        else assert(actual.status==RaycastStatus::NoHit);
    }
}

} // namespace

int run() {
    testAxesReachAndNormalization();testBoundariesAndTies();testAvailabilityAndBorders();
    testInvalidLimitsAndDomain();testFixtureUnderside();testSceneTranslation();testIndependentOracle();
    std::cout<<"Raycast tests passed; centered cells, reach, normals, ties, signed borders, availability, limits and independent box oracle"<<'\n';
return 0;
}
const bool registered=test_harness::add("raycast",run);
}
