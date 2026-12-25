// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::terrain_column {
int run() {
    using P = TerrainProfile;
    constexpr int extreme = std::numeric_limits<int>::max();
    for (const auto p : {P::Classic,P::Uplands,P::Strata,P::Hollows})
        for (auto seed : {0u,1337u,0xffffffffu}) {
            auto s = terrainPreset(p,seed);
            if (!seed) s.maximumSurfaceY = 31;
            for (const GridPosition origin : {GridPosition{-33,0,-1},{0,0,0},{31,0,32},
                                             {-1,0,-32},{extreme,0,-extreme-1}}) {
                for (int y = -16; y <= 32; ++y) {
                    TerrainColumn column;
                    column.fill(BlockType::Grass);
                    assert(sampleTerrainColumn(s,{origin.x,y,origin.z},column));
                    for (int dy=0; dy<ChunkSize; ++dy) {
                        BlockType v{};
                        assert(sampleTerrainBlock(s,{origin.x,y+dy,origin.z},v));
                        assert(column[dy] == v);
                    }
                }
            }
            for (int cy : {-1,0,1,2}) {
                Chunk chunk;
                chunk.blocks.fill(BlockType::Dirt);
                assert(sampleTerrainChunk(s,{-1,cy,1},chunk) == TerrainChunkStatus::Ready);
                for (int y=0; y<ChunkSize; ++y) for (int z=0; z<ChunkSize; ++z)
                    for (int x=0; x<ChunkSize; ++x) {
                        BlockType expected{};
                        assert(sampleTerrainBlock(s,{x-ChunkSize,cy*ChunkSize+y,z+ChunkSize},expected));
                        assert(getChunkBlock(chunk,x,y,z) == expected);
                    }
            }
            Chunk chunk;
            chunk.blocks.fill(BlockType::Stone);
            assert(sampleTerrainChunk(s,{extreme,3,0},chunk)==TerrainChunkStatus::CoordinateOutOfRange);
            assert(chunk.blocks.front()==BlockType::Stone);
        }
return 0;
}
const bool registered=test_harness::add("terrain_column",run);
}
