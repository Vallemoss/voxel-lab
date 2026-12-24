// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_REGION_HPP
#define VOXEL_LAB_REGION_HPP

#include "Chunk.hpp"
#include "Coordinates.hpp"

// Small in-memory grouping; no files, streaming or automatic loading yet
constexpr int RegionWidth = 2;
constexpr int RegionHeight = 2;
constexpr int RegionDepth = 2;
static_assert(RegionWidth > 0 && RegionHeight > 0 && RegionDepth > 0, "Region dimensions must be positive");
constexpr std::size_t RegionChunkCount = static_cast<std::size_t>(RegionWidth) * RegionHeight * RegionDepth;
static_assert(RegionChunkCount <= 8, "Keep this prototype region within the stack-storage budget");
constexpr std::size_t RegionCellCount = RegionChunkCount * ChunkCellCount;

struct Region {
    GridPosition position;
    std::array<Chunk, RegionChunkCount> chunks{};
};

// Return a read-only view while the owning region remains alive and unchanged.
const Chunk* findRegionChunk(const Region& region, const GridPosition& chunkPosition);

// Public block coordinates are global; array indices remain local
BlockType getRegionBlock(const Region& region, int x, int y, int z);
bool setRegionBlock(Region& region, int x, int y, int z, BlockType type);
std::size_t countRegionBlocks(const Region& region);

#endif
