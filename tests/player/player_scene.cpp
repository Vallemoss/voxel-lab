// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/PlayerTestScene.hpp"
#include "player/PlayerPhysics.hpp"
#include "render/geometry/Surface.hpp"
#include "render/geometry/Mesh.hpp"
#include <cassert>
#include <iostream>
namespace voxel_tests::player_scene {
#ifdef NDEBUG
#error "Player scene tests require active assertions"
#endif

int run() {
    World world;assert(initializePlayerTestWorld(world));
    assert(countRegions(world)==4&&countBlocks(world)==PlayerSceneBlockCount);
    assert(getBlock(world,-16,8,-16)==BlockType::Grass&&getBlock(world,15,8,15)==BlockType::Grass);
    assert(getBlock(world,-8,8,4)==BlockType::Air&&getBlock(world,-7,8,5)==BlockType::Air);
    assert(getBlock(world,0,9,0)==BlockType::Dirt&&getBlock(world,0,10,0)==BlockType::Grass);
    assert(getBlock(world,-4,11,3)==BlockType::Dirt&&getBlock(world,4,11,1)==BlockType::Dirt);
    assert(getBlock(world,2,9,-3)==BlockType::Dirt);
    assert(queryBlock(world,-17,8,0).status==BlockQueryStatus::Available); // Known Air beyond the floor
    assert(queryBlock(world,32,8,0).status==BlockQueryStatus::RegionMissing);
    std::size_t faces=0,meshIndices=0,represented=0,batches=0,oracleFaces=0;
    for(int z:{-1,0})for(int x:{-1,0}) {
        const auto surface=buildChunkSurface(world,{x,0,z});
        assert(surface.status==SurfaceStatus::Ready&&surface.missingNeighborFaces==0);
        faces+=surface.faces.size();
        const auto mesh=buildChunkMesh(world,{x,0,z});
        assert(mesh.status==SurfaceStatus::Ready);
        meshIndices+=mesh.indices.size();represented+=mesh.representedBlocks;
        for(const auto& range:mesh.materials)if(range.indexCount)batches++;
    }
    const int directions[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
    for(int y=8;y<=11;++y)for(int z=-16;z<16;++z)for(int x=-16;x<16;++x) {
        if(getBlock(world,x,y,z)==BlockType::Air)continue;
        for(const auto& d:directions)if(getBlock(world,x+d[0],y+d[1],z+d[2])==BlockType::Air)++oracleFaces;
    }
    assert(faces==oracleFaces&&meshIndices==faces*6&&represented==PlayerSceneBlockCount);
    // Initial eye (6,13,8) produces feet Y=11.38, above the new floor
    PlayerBody body;assert(setPlayerEyePosition(body,{6,13,8}));
    PlayerPhysicsState state;
    for(int i=0;i<180;++i)assert(advancePlayerPhysics(world,body,state,{},false,PlayerPhysicsTick).status==PlayerPhysicsStatus::Completed);
    assert(state.grounded&&body.feet[1]==8.5);
    const auto notifications=world.changes.chunks;
    assert(!restorePlayerTestRegion(world,{0,0,0})&&!restorePlayerTestRegion(world,{1,0,0}));
    assert(world.changes.chunks==notifications&&countBlocks(world)==1055);
    assert(setBlock(world,10,9,10,BlockType::Dirt));
    assert(removeRegion(world,{-1,0,-1}));
    assert(restorePlayerTestRegion(world,{-1,0,-1}));
    assert(countBlocks(world)==1056&&getBlock(world,10,9,10)==BlockType::Dirt);
    assert(initializePlayerTestWorld(world)&&countBlocks(world)==1055);
    assert(initializeTestWorld(world)&&countBlocks(world)==27); // Original CPU fixture remains independent
    std::cout<<"Player scene tests passed; 1055 blocks; "<<faces<<" faces; "<<meshIndices/3
        <<" triangles; "<<batches<<" indexed draws; four regions; independent original fixture"<<'\n';
return 0;
}
const bool registered=test_harness::add("player_scene",run);
}
