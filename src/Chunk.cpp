// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Chunk.hpp"

namespace {

// X varies first, then Z, then Y; callers validate local coordinates
std::size_t chunkIndex(int x, int y, int z) {
    return static_cast<std::size_t>(x) + static_cast<std::size_t>(ChunkSize) * (static_cast<std::size_t>(z) + static_cast<std::size_t>(ChunkSize) * static_cast<std::size_t>(y));
}

} // namespace

bool isInsideChunk(int x, int y, int z) {
    return x >= 0 && x < ChunkSize
        && y >= 0 && y < ChunkSize
        && z >= 0 && z < ChunkSize;
}

BlockType getChunkBlock(const Chunk& chunk, int x, int y, int z) {
    if (!isInsideChunk(x, y, z)) {
        return BlockType::Air;
    }
    return chunk.blocks[chunkIndex(x, y, z)];
}

bool setChunkBlock(Chunk& chunk, int x, int y, int z, BlockType type) {
    if (!isInsideChunk(x, y, z)) {
        return false;
    }
    chunk.blocks[chunkIndex(x, y, z)] = type;
    return true;
}

std::size_t countChunkBlocks(const Chunk& chunk) {
    std::size_t count = 0;
    for (BlockType block : chunk.blocks) {
        if (block != BlockType::Air) {
            ++count;
        }
    }
    return count;
}