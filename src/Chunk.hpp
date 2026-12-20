// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_CHUNK_HPP
#define VOXEL_LAB_CHUNK_HPP

#include "Block.hpp"

#include <array>
#include <cstddef>

// Initial storage size, not a performance or save-format guarantee
constexpr int ChunkSize = 16;
static_assert(ChunkSize > 0 && ChunkSize <= 16, "Keep prototype chunks within the stack-storage budget");
constexpr std::size_t ChunkCellCount = static_cast<std::size_t>(ChunkSize) * ChunkSize * ChunkSize;

struct Chunk {
    std::array<BlockType, ChunkCellCount> blocks{};
};

bool isInsideChunk(int x, int y, int z);
BlockType getChunkBlock(const Chunk& chunk, int x, int y, int z);
bool setChunkBlock(Chunk& chunk, int x, int y, int z, BlockType type);
std::size_t countChunkBlocks(const Chunk& chunk);

#endif