// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainScene.hpp"
#include "render/geometry/Mesh.hpp"
#include "player/PlayerPhysics.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
namespace voxel_tests::terrain_scene {
#ifdef NDEBUG
#error "Terrain scene tests require active assertions"
#endif

namespace {
using HeightMap=std::array<std::array<int,32>,32>;
HeightMap sampleMap(const TerrainSettings& settings) {
    HeightMap heights{};
    for (int z=-16;z<16;++z)for (int x=-16;x<16;++x)
        assert(sampleTerrainHeight(settings,x,z,heights[z+16][x+16]));
    return heights;
}

void verifyGeometry(const TerrainSettings& settings,bool report=false) {
    auto world=createTerrainWorld(settings);assert(world);
    const auto heights=sampleMap(settings);
    assert(countRegions(*world)==8);
    assert(!world->changes.chunks.empty());
    for (const auto& [key,region]:world->regions) {
        assert(samePosition(region.position,{key[0],key[1],key[2]}));
    }
    std::size_t occupied=0,faces=0,represented=0;
    // Independent column oracle: one top, one bottom, height differences and outer walls.
    auto heightAt=[&](int x,int z) {
        return x>=-16 && x<16 && z>=-16 && z<16 ? heights[z+16][x+16] : -1;
    };
    for (int z=-16;z<16;++z)for (int x=-16;x<16;++x) {
        const int h=heightAt(x,z);occupied+=static_cast<std::size_t>(h+1);faces+=2;
        for (const auto offset:std::array<std::array<int,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}) {
            const int neighbor=heightAt(x+offset[0],z+offset[1]);
            if (h>neighbor) faces+=static_cast<std::size_t>(h-neighbor);
        }
        for (int y=0;y<=h;++y)
            if (y==0 || y==h || y>heightAt(x-1,z) || y>heightAt(x+1,z)
                || y>heightAt(x,z-1) || y>heightAt(x,z+1)) ++represented;
    }
    // All allocated cells must be known, including padding outside the generated columns.
    for (int y=0;y<=63;++y)for (int z=-32;z<=31;++z)for (int x=-32;x<=31;++x) {
        const auto q=queryBlock(*world,x,y,z);assert(q.status==BlockQueryStatus::Available);
        const int h=heightAt(x,z);
        const auto expected=y>h ? BlockType::Air : y==h ? BlockType::Grass : BlockType::Dirt;
        assert(q.type==expected);
    }
    assert(queryBlock(*world,-33,8,0).status==BlockQueryStatus::RegionMissing);
    assert(queryBlock(*world,32,8,0).status==BlockQueryStatus::RegionMissing);
    assert(queryBlock(*world,0,-1,0).status==BlockQueryStatus::RegionMissing);
    assert(queryBlock(*world,0,64,0).status==BlockQueryStatus::RegionMissing);
    assert(countBlocks(*world)==occupied);
    std::size_t blocks=0,visible=0,vertices=0,indices=0,missing=0,nonempty=0;
    for (int y=0;y<4;++y)for (int z=-2;z<2;++z)for (int x=-2;x<2;++x) {
        const auto mesh=buildChunkMesh(*world,{x,y,z});assert(mesh.status==SurfaceStatus::Ready);
        blocks+=mesh.opaqueBlocks;visible+=mesh.representedBlocks;
        vertices+=mesh.vertices.size();indices+=mesh.indices.size();missing+=mesh.missingNeighborFaces;
        assert(mesh.coordinateBoundaryFaces==0);
        if (!mesh.indices.empty()) ++nonempty;
        for (const auto index:mesh.indices) assert(index<mesh.vertices.size());
    }
    assert(blocks==occupied && visible==represented && vertices==4*faces && indices==6*faces);
    assert(missing==1024); // The lower neighbor at Y=-1 is deliberately outside the known world.
    if (report) std::cout<<"Terrain oracle: blocks "<<occupied<<"; represented "<<represented
        <<"; faces "<<faces<<"; triangles "<<2*faces<<"; nonempty chunks "<<nonempty<<'\n';
}

void verifyPlaced(const World& world,const PlayerBody& body) {
    Aabb bounds;assert(playerBounds(body,bounds));
    assert(queryWorldBox(world,bounds).status==CollisionStatus::Clear);
    const auto support=sweepWorldAxis(world,bounds,1,-PlayerGroundProbe);
    assert(support.collision.status==CollisionStatus::Solid && support.distance==0.0);
}

void verifySpawn() {
    auto world=createTerrainWorld({});assert(world);PlayerBody player;
    const auto changes=world->changes.chunks;const auto blocks=countBlocks(*world);
    auto result=trySpawnTerrainPlayer(*world,player);
    assert(result.status==TerrainSpawnStatus::Placed && result.testedColumns==1);
    assert((player.feet==CollisionVector{0.0,16.5,0.0}));verifyPlaced(*world,player);
    assert(world->changes.chunks==changes && countBlocks(*world)==blocks);
    PlayerPhysicsState physics;
    auto step=advancePlayerPhysics(*world,player,physics,{0.0,0.0,0.0},false,PlayerPhysicsTick);
    assert(step.status==PlayerPhysicsStatus::Completed && physics.grounded && physics.support==GroundSupport::Solid);
    step=advancePlayerPhysics(*world,player,physics,{0.0,0.0,0.0},true,PlayerPhysicsTick);
    assert(step.status==PlayerPhysicsStatus::Completed && step.jumped && player.feet[1]>16.5);

    // Reset observes edited blocks, not the procedural sampler's original answer.
    assert(setBlock(*world,0,40,0,BlockType::Dirt));
    assert(trySpawnTerrainPlayer(*world,player).status==TerrainSpawnStatus::Placed);
    assert(player.feet[1]==40.5);verifyPlaced(*world,player);
    for (int y=0;y<=63;++y)assert(setBlock(*world,0,y,0,BlockType::Air));
    result=trySpawnTerrainPlayer(*world,player);
    assert(result.status==TerrainSpawnStatus::Placed && result.testedColumns==2);
    assert(player.feet[0]==-1.0 && player.feet[2]==-1.0);verifyPlaced(*world,player);

    auto upper=createTerrainWorld({1337,31,31});assert(upper);
    assert(trySpawnTerrainPlayer(*upper,player).status==TerrainSpawnStatus::Placed);
    assert(player.feet[1]==31.5);verifyPlaced(*upper,player);
    assert(setBlock(*upper,0,63,0,BlockType::Dirt));
    result=trySpawnTerrainPlayer(*upper,player);
    assert(result.status==TerrainSpawnStatus::Placed && result.testedColumns>1);verifyPlaced(*upper,player);
    for (int z=-16;z<16;++z)for (int x=-16;x<16;++x)assert(setBlock(*upper,x,63,z,BlockType::Dirt));
    const auto before=player.feet;
    result=trySpawnTerrainPlayer(*upper,player);
    assert(result.status==TerrainSpawnStatus::NoSafePosition && result.testedColumns==TerrainSpawnColumnLimit);
    assert(player.feet==before);

    auto flat=createTerrainWorld({1337,0,0});assert(flat);
    assert(trySpawnTerrainPlayer(*flat,player).status==TerrainSpawnStatus::Placed && player.feet[1]==0.5);
    player.width=2.4;
    assert(trySpawnTerrainPlayer(*flat,player).status==TerrainSpawnStatus::Placed);verifyPlaced(*flat,player);
    player.width=-1;
    result=trySpawnTerrainPlayer(*flat,player);
    assert(result.status==TerrainSpawnStatus::InvalidBody && result.queriedCells==0 && result.testedColumns==0);
    player=PlayerBody{};player.feet[0]=std::numeric_limits<double>::quiet_NaN();
    assert(trySpawnTerrainPlayer(*flat,player).status==TerrainSpawnStatus::Placed);verifyPlaced(*flat,player);
    for (int y:{0,1})for (int z:{-1,0})for (int x:{-1,0}) {
        if (y==1)assert(removeRegion(*flat,{x,y,z}));
    }
    const auto safeFeet=player.feet;
    result=trySpawnTerrainPlayer(*flat,player);
    assert(result.status==TerrainSpawnStatus::NoSafePosition && result.testedColumns==TerrainSpawnColumnLimit);
    assert(player.feet==safeFeet); // Missing upper regions are not assumed empty.

    World empty;
    for (int y:{0,1})for (int z:{-1,0})for (int x:{-1,0})assert(ensureRegion(empty,{x,y,z}));
    result=trySpawnTerrainPlayer(empty,player);
    assert(result.status==TerrainSpawnStatus::NoSafePosition && result.testedColumns==TerrainSpawnColumnLimit);
    assert(result.queriedCells==64*TerrainSpawnColumnLimit && player.feet==safeFeet);
    player.width=1000;
    result=trySpawnTerrainPlayer(*world,player);
    assert(result.status==TerrainSpawnStatus::NoSafePosition && result.testedColumns==TerrainSpawnColumnLimit);
    assert(result.queriedCells<=TerrainSpawnColumnLimit*(64+2*CollisionDefaultCellLimit));
}
} // namespace

int run() {
    assert(!createTerrainWorld({1337,-1,20}));assert(!createTerrainWorld({1337,8,32}));
    assert(!createTerrainWorld({1337,20,8}));
    verifyGeometry({},true);verifyGeometry({42,8,20});verifyGeometry({1337,0,0});verifyGeometry({1337,31,31});
    auto first=createTerrainWorld({});auto second=createTerrainWorld({});assert(first && second && first.get()!=second.get());
    assert(setBlock(*first,0,0,0,BlockType::Air));assert(queryBlock(*second,0,0,0).type==BlockType::Dirt);
    verifySpawn();
    std::cout<<"Terrain construction, mesh and safe-spawn checks passed\n";
return 0;
}
const bool registered=test_harness::add("terrain_scene",run);
}
