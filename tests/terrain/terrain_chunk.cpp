// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>
namespace voxel_tests::terrain_chunk {
#ifdef NDEBUG
#error "Terrain chunk tests require active assertions"
#endif

namespace {
void verifyChunk(const TerrainSettings& settings,const GridPosition& position) {
    Chunk chunk;chunk.blocks.fill(BlockType::Grass);
    assert(sampleTerrainChunk(settings,position,chunk)==TerrainChunkStatus::Ready);
    const auto baseX=static_cast<std::int64_t>(position.x)*ChunkSize;
    const auto baseY=static_cast<std::int64_t>(position.y)*ChunkSize;
    const auto baseZ=static_cast<std::int64_t>(position.z)*ChunkSize;
    for (int z=0;z<ChunkSize;++z)for (int x=0;x<ChunkSize;++x) {
        int height=-1;assert(sampleTerrainHeight(settings,static_cast<int>(baseX+x),static_cast<int>(baseZ+z),height));
        for (int y=0;y<ChunkSize;++y) {
            const auto globalY=baseY+y;
            const auto expected=globalY<0 || globalY>height ? BlockType::Air
                : globalY==height ? BlockType::Grass : BlockType::Dirt;
            assert(getChunkBlock(chunk,x,y,z)==expected);
            BlockType single=BlockType::Air;
            assert(sampleTerrainBlock(settings,{static_cast<int>(baseX+x),static_cast<int>(globalY),static_cast<int>(baseZ+z)},single));
            assert(single==expected);
        }
    }
}

void verifyFailures() {
    Chunk output;output.blocks.fill(BlockType::Dirt);const auto before=output.blocks;
    for (const auto settings:std::array<TerrainSettings,3>{{{1337,-1,20},{1337,20,8},{1337,8,32}}}) {
        assert(sampleTerrainChunk(settings,{0,0,0},output)==TerrainChunkStatus::InvalidSettings);
        assert(output.blocks==before);
    }
    const int minimum=std::numeric_limits<int>::min()/ChunkSize;
    const int maximum=std::numeric_limits<int>::max()/ChunkSize;
    for (int axis=0;axis<3;++axis)for (int bad:{minimum-1,maximum+1,std::numeric_limits<int>::min(),std::numeric_limits<int>::max()}) {
        GridPosition position;
        if (axis==0)position.x=bad;else if (axis==1)position.y=bad;else position.z=bad;
        assert(sampleTerrainChunk({},position,output)==TerrainChunkStatus::CoordinateOutOfRange);
        assert(output.blocks==before);
    }
    verifyChunk({}, {minimum,0,maximum});verifyChunk({}, {maximum,0,minimum});
    verifyChunk({}, {0,minimum,0});verifyChunk({}, {0,maximum,0});
}

void verifyFrozenCells() {
    Chunk lower,upper,negative;
    assert(sampleTerrainChunk({}, {0,0,0},lower)==TerrainChunkStatus::Ready);
    assert(sampleTerrainChunk({}, {0,1,0},upper)==TerrainChunkStatus::Ready);
    assert(getChunkBlock(lower,0,15,0)==BlockType::Dirt);
    assert(getChunkBlock(upper,0,0,0)==BlockType::Grass);
    assert(getChunkBlock(upper,0,1,0)==BlockType::Air);
    assert(sampleTerrainChunk({}, {-2,1,0},negative)==TerrainChunkStatus::Ready);
    assert(getChunkBlock(negative,15,1,15)==BlockType::Dirt);
    assert(getChunkBlock(negative,15,2,15)==BlockType::Grass); // Global (-17,18,15).
    assert(getChunkBlock(negative,15,3,15)==BlockType::Air);
}

void verifyOrderAndSeams() {
    std::vector<GridPosition> positions;
    for (int y=-1;y<=2;++y)for (int z=-2;z<=1;++z)for (int x=-2;x<=1;++x)positions.push_back({x,y,z});
    std::vector<Chunk> forward(positions.size());
    for (std::size_t i=0;i<positions.size();++i)
        assert(sampleTerrainChunk({},positions[i],forward[i])==TerrainChunkStatus::Ready);
    for (std::size_t i=positions.size();i-- >0;) {
        Chunk otherSeed,repeat;
        assert(sampleTerrainChunk({42,8,20},positions[i],otherSeed)==TerrainChunkStatus::Ready);
        assert(sampleTerrainChunk({},positions[i],repeat)==TerrainChunkStatus::Ready);
        assert(repeat.blocks==forward[i].blocks);
        verifyChunk({},positions[i]);
    }
    // Check both cells across X=0, X=16, Z=0 and Y=16; their types need not be equal.
    for (const auto position:std::array<GridPosition,6>{{{-1,0,-1},{0,0,-1},{1,0,-1},{-1,0,0},{0,0,0},{0,1,0}}})
        verifyChunk({42,8,20},position);
}
} // namespace

int run() {
    verifyFailures();verifyFrozenCells();verifyOrderAndSeams();
    for (const auto settings:std::array<TerrainSettings,3>{{{1337,0,0},{1337,31,31},{42,8,20}}})
        for (int y=-1;y<=2;++y)verifyChunk(settings,{-1,y,0});
    std::cout<<"Terrain chunk tests passed; global/local coordinates, signed seams, vertical layers, fixed cells, order and failure preservation\n";
return 0;
}
const bool registered=test_harness::add("terrain_chunk",run);
}
