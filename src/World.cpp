// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "World.hpp"

// Keep the finite scene contract while its storage changes
bool isInsideWorld(int x, int y, int z) {
    return x >= 0 && x < WorldWidth
        && y >= 0 && y < WorldHeight
        && z >= 0 && z < WorldDepth;
}

BlockType getBlock(const World& world, int x, int y, int z) {
    if (!isInsideWorld(x, y, z)) {
        return BlockType::Air;
    }
    return getRegionBlock(world.region, x, y, z);
}

bool setBlock(World& world, int x, int y, int z, BlockType type) {
    if (!isInsideWorld(x, y, z)) {
        return false;
    }
    return setRegionBlock(world.region, x, y, z, type);
}

// Reset storage and reproduce the existing 27-block scene
void initializeTestWorld(World& world) {
    world.region = Region{};
    for (int z = 0; z < WorldDepth; ++z) {
        for (int x = 0; x < WorldWidth; ++x) {
            setBlock(world, x, 0, z, BlockType::Grass);
        }
    }
    const int centerX = WorldWidth / 2;
    const int centerZ = WorldDepth / 2;
    setBlock(world, centerX, 1, centerZ, BlockType::Dirt);
    setBlock(world, centerX, 2, centerZ, BlockType::Grass);
}

// Count the logical scene, not the region's unused capacity
std::size_t countBlocks(const World& world) {
    std::size_t count = 0;
    for (int y = 0; y < WorldHeight; ++y) {
        for (int z = 0; z < WorldDepth; ++z) {
            for (int x = 0; x < WorldWidth; ++x) {
                if (getBlock(world, x, y, z) != BlockType::Air) {
                    ++count;
                }
            }
        }
    }
    return count;
}