// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_WORLD_HPP
#define VOXEL_LAB_WORLD_HPP

#include <array>
#include <cstddef>

// Finite test-grid dimensions
constexpr int WorldWidth = 5;
constexpr int WorldHeight = 3;
constexpr int WorldDepth = 5;
static_assert(WorldWidth >= 3 && WorldHeight >= 3 && WorldDepth >= 3, "The test world needs at least three cells on each axis");
constexpr std::size_t WorldCellCount = static_cast<std::size_t>(WorldWidth) * WorldHeight * WorldDepth;

// Prototype cell types; these values are not a save-file format
enum class BlockType {
    Air = 0,
    Grass = 1,
    Dirt = 2
};

struct World {
    std::array<BlockType, WorldCellCount> blocks{};
};

bool isInsideWorld(int x, int y, int z);
BlockType getBlock(const World& world, int x, int y, int z);
bool setBlock(World& world, int x, int y, int z, BlockType type);
void initializeTestWorld(World& world);
std::size_t countBlocks(const World& world);

#endif