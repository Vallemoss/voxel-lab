// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "world/Chunk.hpp"
#include "world/Coordinates.hpp"
#include "world/Region.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <limits>
namespace voxel_tests::chunk {
#ifdef NDEBUG
#error "Chunk data tests require active assertions"
#endif

namespace {

BlockType testMaterial(int x, int y, int z) {
    const int value = (x + 2 * y + z + z / 3) % 3;
    if (value == 0) {
        return BlockType::Air;
    }
    return value == 1 ? BlockType::Grass : BlockType::Dirt;
}

// Recompose in a wider type so extreme signed coordinates remain testable
void checkSplit(const GridPosition& position) {
    const ChunkAddress block = splitBlockPosition(position);
    const RegionAddress chunk = splitChunkPosition(block.chunk);
    const std::array<int, 3> input = {position.x, position.y, position.z};
    const std::array<int, 3> chunks = {block.chunk.x, block.chunk.y, block.chunk.z};
    const std::array<int, 3> locals = {block.local.x, block.local.y, block.local.z};
    const std::array<int, 3> regions = {chunk.region.x, chunk.region.y, chunk.region.z};
    const std::array<int, 3> localChunks = {chunk.localChunk.x, chunk.localChunk.y, chunk.localChunk.z};
    const std::array<int, 3> sizes = {RegionWidth, RegionHeight, RegionDepth};
    for (std::size_t axis = 0; axis < input.size(); ++axis) {
        assert(locals[axis] >= 0 && locals[axis] < ChunkSize);
        assert(localChunks[axis] >= 0 && localChunks[axis] < sizes[axis]);
        assert(static_cast<long long>(chunks[axis]) * ChunkSize + locals[axis] == input[axis]);
        assert(static_cast<long long>(regions[axis]) * sizes[axis] + localChunks[axis] == chunks[axis]);
    }
}

void testCoordinates() {
    const ChunkAddress negative = splitBlockPosition({-1, -ChunkSize, -ChunkSize - 1});
    assert(samePosition(negative.chunk, {-1, -1, -2}));
    assert(samePosition(negative.local, {ChunkSize - 1, 0, ChunkSize - 1}));
    const RegionAddress negativeRegion = splitChunkPosition({-1, -1, -1});
    assert(samePosition(negativeRegion.region, {-1, -1, -1}));
    assert(samePosition(negativeRegion.localChunk, {RegionWidth - 1, RegionHeight - 1, RegionDepth - 1}));
    for (int value = -4 * ChunkSize - 1; value <= 4 * ChunkSize + 1; ++value) {
        checkSplit({value, value + 1, -value});
    }
    checkSplit({std::numeric_limits<int>::min(), 0, std::numeric_limits<int>::max()});
    checkSplit({std::numeric_limits<int>::max(), std::numeric_limits<int>::min(), -1});
    checkSplit({-17, 35, -48});
}

void testChunkStorage() {
    Chunk chunk;
    assert(countChunkBlocks(chunk) == 0);
    std::size_t expected = 0;
    for (int y = 0; y < ChunkSize; ++y) {
        for (int z = 0; z < ChunkSize; ++z) {
            for (int x = 0; x < ChunkSize; ++x) {
                const BlockType type = testMaterial(x, y, z);
                assert(setChunkBlock(chunk, x, y, z, type));
                if (type != BlockType::Air) {
                    ++expected;
                }
            }
        }
    }
    for (int y = 0; y < ChunkSize; ++y) {
        for (int z = 0; z < ChunkSize; ++z) {
            for (int x = 0; x < ChunkSize; ++x) {
                assert(getChunkBlock(chunk, x, y, z) == testMaterial(x, y, z));
            }
        }
    }
    assert(countChunkBlocks(chunk) == expected);
    const auto before = chunk.blocks;
    const std::array<GridPosition, 6> outside = {{{-1, 0, 0}, {ChunkSize, 0, 0},
        {0, -1, 0}, {0, ChunkSize, 0}, {0, 0, -1}, {0, 0, ChunkSize}}};
    for (const GridPosition& p : outside) {
        assert(!setChunkBlock(chunk, p.x, p.y, p.z, BlockType::Dirt));
        assert(getChunkBlock(chunk, p.x, p.y, p.z) == BlockType::Air);
    }
    assert(chunk.blocks == before);
    assert(setChunkBlock(chunk, 0, 0, 0, BlockType::Grass));
    assert(countChunkBlocks(chunk) == expected + 1);
    assert(setChunkBlock(chunk, 0, 0, 0, BlockType::Dirt));
    assert(countChunkBlocks(chunk) == expected + 1);
    assert(setChunkBlock(chunk, 0, 0, 0, BlockType::Air));
    assert(countChunkBlocks(chunk) == expected);
}

void testRegionStorage() {
    Region region;
    region.position = {-1, 0, -1};
    assert(countRegionBlocks(region) == 0);
    const int width = RegionWidth * ChunkSize;
    const int height = RegionHeight * ChunkSize;
    const int depth = RegionDepth * ChunkSize;
    std::size_t expected = 0;
    for (int y = 0; y < height; ++y) {
        for (int z = 0; z < depth; ++z) {
            for (int x = 0; x < width; ++x) {
                const BlockType type = testMaterial(x, y, z);
                assert(setRegionBlock(region, x - width, y, z - depth, type));
                if (type != BlockType::Air) {
                    ++expected;
                }
            }
        }
    }
    for (int y = 0; y < height; ++y) {
        for (int z = 0; z < depth; ++z) {
            for (int x = 0; x < width; ++x) {
                assert(getRegionBlock(region, x - width, y, z - depth) == testMaterial(x, y, z));
            }
        }
    }
    assert(countRegionBlocks(region) == expected);
    const auto before = region.chunks;
    const std::array<GridPosition, 6> outside = {{{-width - 1, 0, -depth}, {0, 0, -depth},
        {-width, -1, -depth}, {-width, height, -depth}, {-width, 0, -depth - 1}, {-width, 0, 0}}};
    for (const GridPosition& p : outside) {
        assert(!setRegionBlock(region, p.x, p.y, p.z, BlockType::Dirt));
        assert(getRegionBlock(region, p.x, p.y, p.z) == BlockType::Air);
    }
    for (std::size_t i = 0; i < before.size(); ++i) {
        assert(region.chunks[i].blocks == before[i].blocks);
    }
}

void testRegionBoundary() {
    Region left;
    left.position = {-1, 0, 0};
    Region right;
    assert(setRegionBlock(left, -1, 0, 0, BlockType::Grass));
    assert(setRegionBlock(right, 0, 0, 0, BlockType::Dirt));
    assert(getRegionBlock(left, -1, 0, 0) == BlockType::Grass);
    assert(getRegionBlock(right, 0, 0, 0) == BlockType::Dirt);
    assert(getRegionBlock(right, -1, 0, 0) == BlockType::Air);
    assert(!setRegionBlock(left, 0, 0, 0, BlockType::Dirt));
    assert(countRegionBlocks(left) == 1 && countRegionBlocks(right) == 1);
}

} // namespace

int run() {
    testCoordinates();
    testChunkStorage();
    testRegionStorage();
    testRegionBoundary();
    std::cout << "Chunk data tests passed; cells per chunk: " << ChunkCellCount << "; chunks per region: " << RegionChunkCount << "; cells per region: " << RegionCellCount << '\n';
    return 0;
return 0;
}
const bool registered=test_harness::add("chunk",run);
}
