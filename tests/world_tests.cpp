// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "../src/World.hpp"

#include <cassert>
#include <iostream>

// Data checks: compile without NDEBUG so assertions remain active
int main() {
    World world;
    assert(countBlocks(world) == 0);
    assert(isInsideWorld(0, 0, 0));
    assert(isInsideWorld(WorldWidth - 1, WorldHeight - 1, WorldDepth - 1));

    // Distinct axis boundaries must address distinct cells
    assert(setBlock(world, 0, 0, 0, BlockType::Grass));
    assert(setBlock(world, WorldWidth - 1, 0, 0, BlockType::Dirt));
    assert(setBlock(world, 0, 0, WorldDepth - 1, BlockType::Dirt));
    assert(setBlock(world, 0, WorldHeight - 1, 0, BlockType::Dirt));
    assert(setBlock(world, WorldWidth - 1, WorldHeight - 1, WorldDepth - 1, BlockType::Grass));
    assert(countBlocks(world) == 5);
    assert(getBlock(world, 0, 0, 0) == BlockType::Grass);
    assert(getBlock(world, WorldWidth - 1, 0, 0) == BlockType::Dirt);
    assert(getBlock(world, 0, 0, WorldDepth - 1) == BlockType::Dirt);
    assert(getBlock(world, 0, WorldHeight - 1, 0) == BlockType::Dirt);
    assert(getBlock(world, WorldWidth - 1, WorldHeight - 1, WorldDepth - 1) == BlockType::Grass);
    assert(getBlock(world, 1, 1, 1) == BlockType::Air);

    // Invalid writes preserve the entire array; invalid reads return Air
    const auto beforeInvalidWrites = world.region.chunks;
    assert(!setBlock(world, -1, 0, 0, BlockType::Dirt));
    assert(!setBlock(world, WorldWidth, 0, 0, BlockType::Dirt));
    assert(!setBlock(world, 0, -1, 0, BlockType::Dirt));
    assert(!setBlock(world, 0, WorldHeight, 0, BlockType::Dirt));
    assert(!setBlock(world, 0, 0, -1, BlockType::Dirt));
    assert(!setBlock(world, 0, 0, WorldDepth, BlockType::Dirt));
    for (std::size_t i = 0; i < beforeInvalidWrites.size(); ++i) {
        assert(world.region.chunks[i].blocks == beforeInvalidWrites[i].blocks);
    }
    assert(getBlock(world, -1, 0, 0) == BlockType::Air);
    assert(getBlock(world, WorldWidth, 0, 0) == BlockType::Air);
    assert(getBlock(world, 0, -1, 0) == BlockType::Air);
    assert(getBlock(world, 0, WorldHeight, 0) == BlockType::Air);
    assert(getBlock(world, 0, 0, -1) == BlockType::Air);
    assert(getBlock(world, 0, 0, WorldDepth) == BlockType::Air);

    // Replacing and removing a cell must not create extra occupied cells
    assert(setBlock(world, 0, 0, 0, BlockType::Dirt));
    assert(countBlocks(world) == 5);
    assert(setBlock(world, 0, 0, 0, BlockType::Air));
    assert(countBlocks(world) == 4);

    // Test-scene contents and repeatable initialization
    initializeTestWorld(world);
    const std::size_t expected = static_cast<std::size_t>(WorldWidth) * WorldDepth + 2;
    assert(countBlocks(world) == expected);
    assert(getBlock(world, 0, 0, 0) == BlockType::Grass);
    assert(getBlock(world, WorldWidth / 2, 1, WorldDepth / 2) == BlockType::Dirt);
    assert(getBlock(world, WorldWidth / 2, 2, WorldDepth / 2) == BlockType::Grass);
    assert(getBlock(world, 0, 1, 0) == BlockType::Air);
    assert(setBlock(world, 0, 1, 0, BlockType::Dirt));
    assert(countBlocks(world) == expected + 1);
    initializeTestWorld(world);
    assert(countBlocks(world) == expected);
    assert(getBlock(world, 0, 1, 0) == BlockType::Air);

    // Storage outside the finite scene must not change its logical count
    assert(samePosition(world.region.position, {0, 0, 0}));
    assert(countRegionBlocks(world.region) == expected);
    if (WorldWidth < RegionWidth * ChunkSize) {
        assert(setRegionBlock(world.region, WorldWidth, 0, 0, BlockType::Dirt));
        assert(getBlock(world, WorldWidth, 0, 0) == BlockType::Air);
        assert(countBlocks(world) == expected);
        assert(countRegionBlocks(world.region) == expected + 1);
        initializeTestWorld(world);
        assert(countRegionBlocks(world.region) == expected);
    }

    std::cout << "World tests passed; cells: " << WorldCellCount << "; blocks: " << countBlocks(world) << '\n';
    return 0;
}