// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/BenchmarkScene.hpp"
#include "render/geometry/Mesh.hpp"
#include "world/World.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <string_view>
namespace voxel_tests::benchmark_scene {
#ifdef NDEBUG
#error "Benchmark scene tests require active assertions"
#endif

namespace {
bool islandAt(int chunk, BenchmarkScene scene) { return scene == BenchmarkScene::Islands64 || chunk == 0 || chunk == 3; }

void syntheticScene(BenchmarkScene scene) {
    World world;assert(initializeBenchmarkScene(world,scene));
    const auto* spec=benchmarkSceneSpec(scene);assert(spec);
    const std::size_t islands=scene==BenchmarkScene::Islands8?8:64;
    assert(countRegions(world)==8 && countBlocks(world)==27*islands);
    assert(spec->expectedOccupiedBlocks==27*islands && spec->expectedRegions==8 && spec->expectedMeshes==islands);
    assert(spec->farPlane==250.0f && spec->nearPlane==0.1f && spec->verticalFovDegrees==45.0f);
    assert((spec->renderEye==std::array<double,3>{112,104,112}));
    assert((spec->renderTarget==std::array<double,3>{32,24,32}));
    // Exhaustive cell oracle: all 8 regions are known, with only 3x3x3 centers occupied
    std::size_t occupied=0;
    for(int z=0;z<64;++z)for(int y=0;y<64;++y)for(int x=0;x<64;++x) {
        const bool expected=islandAt(x/16,scene)&&islandAt(y/16,scene)&&islandAt(z/16,scene)
            && x%16>=7&&x%16<=9 && y%16>=7&&y%16<=9 && z%16>=7&&z%16<=9;
        const auto query=queryBlock(world,x,y,z);assert(query.status==BlockQueryStatus::Available);
        assert(query.type==(expected?BlockType::Grass:BlockType::Air));if(expected)++occupied;
    }
    assert(occupied==27*islands);
    std::size_t meshes=0,represented=0,triangles=0,materials=0;
    for(int z=0;z<4;++z)for(int y=0;y<4;++y)for(int x=0;x<4;++x) {
        const auto mesh=buildChunkMesh(world,{x,y,z});assert(mesh.status==SurfaceStatus::Ready);
        const bool expected=islandAt(x,scene)&&islandAt(y,scene)&&islandAt(z,scene);
        if(!expected){assert(mesh.indices.empty()&&!mesh.localBounds.present);continue;}
        ++meshes;represented+=mesh.representedBlocks;triangles+=mesh.indices.size()/3;
        assert(mesh.opaqueBlocks==27 && mesh.representedBlocks==26);
        assert(mesh.indices.size()==54*6 && mesh.vertices.size()==54*4);
        assert(mesh.missingNeighborFaces==0 && mesh.coordinateBoundaryFaces==0);
        assert((mesh.localBounds.min==BoundsPoint{6.5,6.5,6.5}));
        assert((mesh.localBounds.max==BoundsPoint{9.5,9.5,9.5}));
        for(const auto& range:mesh.materials){assert(range.indexCount>0);++materials;}
    }
    assert(meshes==islands && represented==26*islands && triangles==108*islands && materials==3*islands);
    assert(spec->expectedRepresentedBlocks==represented && spec->expectedTriangles==triangles);
    // Reinitialization is deterministic and clears foreign edits/regions
    assert(setBlock(world,0,0,0,BlockType::Dirt));assert(initializeBenchmarkScene(world,scene));
    assert(countRegions(world)==8 && countBlocks(world)==27*islands && getBlock(world,0,0,0)==BlockType::Air);
}

void arenaAndInvalidScene() {
    World world;assert(initializeBenchmarkScene(world,BenchmarkScene::Islands64));
    const auto pending=world.changes.chunks;const auto original=countBlocks(world);
    const auto invalid=static_cast<BenchmarkScene>(99);
    assert(benchmarkSceneSpec(invalid)==nullptr && !initializeBenchmarkScene(world,invalid));
    assert(world.changes.chunks==pending && countBlocks(world)==original && countRegions(world)==8);
    assert(initializeBenchmarkScene(world,BenchmarkScene::Arena));
    const auto* spec=benchmarkSceneSpec(BenchmarkScene::Arena);assert(spec);
    assert(std::string_view(spec->sceneId)=="player_arena_v1");
    assert(countRegions(world)==4 && countBlocks(world)==1055);
    assert(spec->expectedRegions==4 && spec->expectedOccupiedBlocks==1055 && spec->expectedMeshes==4);
    assert(spec->expectedRepresentedBlocks==1055 && spec->expectedTriangles==4540);
    assert((spec->renderEye==std::array<double,3>{32,36,40}));
    assert((spec->renderTarget==std::array<double,3>{0,0,0}));
    assert(spec->farPlane==100.0f);
}
} // namespace

int run() {
    syntheticScene(BenchmarkScene::Islands8);syntheticScene(BenchmarkScene::Islands64);arenaAndInvalidScene();
    std::cout<<"Benchmark scene tests passed; arena compatibility, 8/64 islands, exhaustive cells, tight meshes, deterministic reset and invalid preservation"<<'\n';
return 0;
}
const bool registered=test_harness::add("benchmark_scene",run);
}
