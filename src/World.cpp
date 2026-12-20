// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "World.hpp"

namespace {

// X varies first, then Z, then Y; callers validate coordinates first
std::size_t worldIndex(int x, int y, int z) {
    return static_cast<std::size_t>(x) + static_cast<std::size_t>(WorldWidth) * (static_cast<std::size_t>(z) + static_cast<std::size_t>(WorldDepth) * static_cast<std::size_t>(y));
}

} // namespace

// Coordinate bounds
bool isInsideWorld(int x, int y, int z) {
    return x >= 0 && x < WorldWidth
        && y >= 0 && y < WorldHeight
        && z >= 0 && z < WorldDepth;
}

// Outside this finite prototype, queries return empty space
BlockType getBlock(const World& world, int x, int y, int z) {
    if (!isInsideWorld(x, y, z)) {
        return BlockType::Air;
    }
    return world.blocks[worldIndex(x, y, z)];
}

// Reject invalid coordinates without changing the world
bool setBlock(World& world, int x, int y, int z, BlockType type) {
    if (!isInsideWorld(x, y, z)) {
        return false;
    }
    world.blocks[worldIndex(x, y, z)] = type;
    return true;
}

// Grass platform and a two-block center pillar
void initializeTestWorld(World& world) {
    world.blocks.fill(BlockType::Air);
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

// Count occupied cells, independently of rendering
std::size_t countBlocks(const World& world) {
    std::size_t count = 0;
    for (BlockType block : world.blocks) {
        if (block != BlockType::Air) {
            ++count;
        }
    }
    return count;
}