// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "world/World.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <limits>
namespace voxel_tests::world {
#ifdef NDEBUG
#error "World data tests require active assertions"
#endif

namespace {

GridPosition regionOf(const GridPosition& block) {
    return splitChunkPosition(splitBlockPosition(block).chunk).region;
}

void expectBlock(const World& world, const GridPosition& position, BlockType type) {
    const BlockQuery result = queryBlock(world, position.x, position.y, position.z);
    assert(result.status == BlockQueryStatus::Available);
    assert(result.type == type);
}

void testMissingAndKnownAir() {
    World world;
    assert(countRegions(world) == 0 && countBlocks(world) == 0);
    assert(queryBlock(world, 0, 0, 0).status == BlockQueryStatus::RegionMissing);
    assert(getBlock(world, 0, 0, 0) == BlockType::Air);
    assert(!setBlock(world, 0, 0, 0, BlockType::Dirt));
    assert(countRegions(world) == 0);
    assert(ensureRegion(world, {0, 0, 0}));
    expectBlock(world, {0, 0, 0}, BlockType::Air);
    assert(setBlock(world, 0, 0, 0, BlockType::Grass));
    assert(ensureRegion(world, {0, 0, 0}));
    assert(countRegions(world) == 1);
    expectBlock(world, {0, 0, 0}, BlockType::Grass);

    const Region* origin = findRegion(world, {0, 0, 0});
    assert(origin != nullptr);
    const auto before = origin->chunks;
    const std::array<GridPosition, 8> missing = {{{-1, 0, 0}, {RegionWidth * ChunkSize, 0, 0},
        {0, -1, 0}, {0, RegionHeight * ChunkSize, 0}, {0, 0, -1}, {0, 0, RegionDepth * ChunkSize},
        {std::numeric_limits<int>::min(), 0, 0}, {std::numeric_limits<int>::max(), 0, 0}}};
    for (const GridPosition& p : missing) {
        assert(queryBlock(world, p.x, p.y, p.z).status == BlockQueryStatus::RegionMissing);
        assert(getBlock(world, p.x, p.y, p.z) == BlockType::Air);
        assert(!setBlock(world, p.x, p.y, p.z, BlockType::Dirt));
    }
    assert(countRegions(world) == 1);
    for (std::size_t i = 0; i < before.size(); ++i) {
        assert(origin->chunks[i].blocks == before[i].blocks);
    }
}

void testBordersOnEveryAxis() {
    const std::array<int, 3> regionSizes = {RegionWidth, RegionHeight, RegionDepth};
    for (std::size_t axis = 0; axis < regionSizes.size(); ++axis) {
        World world;
        const int side = regionSizes[axis] * ChunkSize;
        const std::array<int, 10> values = {-side - 1, -side, -ChunkSize - 1, -ChunkSize,
            -1, 0, ChunkSize - 1, ChunkSize, side - 1, side};
        std::size_t uniqueCells = 0;
        for (std::size_t i = 0; i < values.size(); ++i) {
            const int value = values[i];
            GridPosition p;
            if (axis == 0) p.x = value;
            if (axis == 1) p.y = value;
            if (axis == 2) p.z = value;
            assert(ensureRegion(world, regionOf(p)));
            const BlockType type = value % 2 == 0 ? BlockType::Grass : BlockType::Dirt;
            assert(setBlock(world, p.x, p.y, p.z, type));
            bool seen = false;
            for (std::size_t j = 0; j < i; ++j) {
                if (values[j] == value) seen = true;
            }
            if (!seen) ++uniqueCells;
        }
        for (int value : values) {
            GridPosition p;
            if (axis == 0) p.x = value;
            if (axis == 1) p.y = value;
            if (axis == 2) p.z = value;
            expectBlock(world, p, value % 2 == 0 ? BlockType::Grass : BlockType::Dirt);
        }
        assert(countBlocks(world) == uniqueCells);
    }
}

void testDistinctRegionAxes() {
    World world;
    const std::array<GridPosition, 4> positions = {{{0, 0, 0}, {RegionWidth * ChunkSize, 0, 0},
        {0, RegionHeight * ChunkSize, 0}, {0, 0, RegionDepth * ChunkSize}}};
    for (const GridPosition& p : positions) {
        assert(ensureRegion(world, regionOf(p)));
        assert(setBlock(world, p.x, p.y, p.z, BlockType::Dirt));
    }
    assert(countRegions(world) == 4);
    assert(countBlocks(world) == 4);
    assert(setBlock(world, 0, 0, 0, BlockType::Grass));
    expectBlock(world, positions[0], BlockType::Grass);
    for (std::size_t i = 1; i < positions.size(); ++i) {
        expectBlock(world, positions[i], BlockType::Dirt);
    }
}

void testMissingNeighborBecomesAvailable() {
    World world;
    const int border = RegionWidth * ChunkSize;
    assert(ensureRegion(world, {0, 0, 0}));
    assert(setBlock(world, border - 1, 0, 0, BlockType::Grass));
    assert(queryBlock(world, border, 0, 0).status == BlockQueryStatus::RegionMissing);
    assert(ensureRegion(world, {1, 0, 0}));
    expectBlock(world, {border, 0, 0}, BlockType::Air);
    assert(setBlock(world, border, 0, 0, BlockType::Dirt));
    expectBlock(world, {border - 1, 0, 0}, BlockType::Grass);
    expectBlock(world, {border, 0, 0}, BlockType::Dirt);
}

void testLimitAndRemoval() {
    World world;
    assert(ensureRegion(world, {0, 0, 0}));
    assert(setBlock(world, 0, 0, 0, BlockType::Grass));
    const Region* origin = findRegion(world, {0, 0, 0});
    for (std::size_t i = 1; i < WorldRegionLimit; ++i) {
        assert(ensureRegion(world, {static_cast<int>(i), 0, 0}));
    }
    assert(findRegion(world, {0, 0, 0}) == origin);
    assert(countRegions(world) == WorldRegionLimit);
    assert(ensureRegion(world, {0, 0, 0}));
    assert(!ensureRegion(world, {static_cast<int>(WorldRegionLimit), 0, 0}));
    assert(countRegions(world) == WorldRegionLimit);
    expectBlock(world, {0, 0, 0}, BlockType::Grass);
    assert(removeRegion(world, {0, 0, 0}));
    // origin no longer points to a live region; do not dereference it
    assert(findRegion(world, {0, 0, 0}) == nullptr);
    assert(!removeRegion(world, {0, 0, 0}));
    assert(queryBlock(world, 0, 0, 0).status == BlockQueryStatus::RegionMissing);
    assert(countBlocks(world) == 0);
    assert(ensureRegion(world, {0, 0, 0}));
    expectBlock(world, {0, 0, 0}, BlockType::Air);
    assert(countRegions(world) == WorldRegionLimit);
}

void testIntegerExtremes() {
    World world;
    const GridPosition low = {std::numeric_limits<int>::min(), std::numeric_limits<int>::min(), std::numeric_limits<int>::min()};
    const GridPosition high = {std::numeric_limits<int>::max(), std::numeric_limits<int>::max(), std::numeric_limits<int>::max()};
    assert(ensureRegion(world, regionOf(low)));
    assert(ensureRegion(world, regionOf(high)));
    assert(setBlock(world, low.x, low.y, low.z, BlockType::Grass));
    assert(setBlock(world, high.x, high.y, high.z, BlockType::Dirt));
    expectBlock(world, low, BlockType::Grass);
    expectBlock(world, high, BlockType::Dirt);
    assert(countBlocks(world) == 2);
}

void testSceneAndReinitialization() {
    World world;
    assert(initializeTestWorld(world));
    const std::size_t expected = static_cast<std::size_t>(TestSceneWidth) * TestSceneDepth + 2;
    assert(countBlocks(world) == expected);
    assert(countRegions(world) == 4);
    expectBlock(world, TestSceneOrigin, BlockType::Grass);
    const GridPosition center = {TestSceneOrigin.x + TestSceneWidth / 2,
        TestSceneOrigin.y, TestSceneOrigin.z + TestSceneDepth / 2};
    expectBlock(world, {center.x, center.y + 1, center.z}, BlockType::Dirt);
    expectBlock(world, {center.x, center.y + 2, center.z}, BlockType::Grass);
    assert(setBlock(world, center.x, center.y + 1, center.z, BlockType::Grass));
    assert(countBlocks(world) == expected);
    assert(setBlock(world, center.x, center.y + 1, center.z, BlockType::Air));
    assert(countBlocks(world) == expected - 1);
    assert(setBlock(world, RegionWidth * ChunkSize - 1, 0, 0, BlockType::Dirt));
    assert(countBlocks(world) == expected);
    assert(ensureRegion(world, {7, 7, 7}));
    assert(setBlock(world, 7 * RegionWidth * ChunkSize, 7 * RegionHeight * ChunkSize, 7 * RegionDepth * ChunkSize, BlockType::Dirt));
    assert(countBlocks(world) == expected + 1);
    assert(initializeTestWorld(world));
    assert(countRegions(world) == 4 && countBlocks(world) == expected);
    assert(findRegion(world, {7, 7, 7}) == nullptr);
    expectBlock(world, {center.x, center.y + 1, center.z}, BlockType::Dirt);
}

} // namespace

int run() {
    testMissingAndKnownAir();
    testBordersOnEveryAxis();
    testDistinctRegionAxes();
    testMissingNeighborBecomesAvailable();
    testLimitAndRemoval();
    testIntegerExtremes();
    testSceneAndReinitialization();
    World world;
    assert(initializeTestWorld(world));
    std::cout << "World tests passed; scene cells: " << TestSceneCellCount
        << "; scene blocks: " << countBlocks(world) << "; regions: " << countRegions(world) << '\n';
    return 0;
return 0;
}
const bool registered=test_harness::add("world",run);
}
