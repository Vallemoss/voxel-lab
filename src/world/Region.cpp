// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Region.hpp"

namespace {

// Only normalized local chunk coordinates reach this function
std::size_t regionIndex(const GridPosition& localChunk) {
    return static_cast<std::size_t>(localChunk.x) + static_cast<std::size_t>(RegionWidth) * (static_cast<std::size_t>(localChunk.z) + static_cast<std::size_t>(RegionDepth) * static_cast<std::size_t>(localChunk.y));
}

} // namespace

const Chunk* findRegionChunk(const Region& region, const GridPosition& chunkPosition) {
    const auto address = splitChunkPosition(chunkPosition);
    if (!samePosition(address.region, region.position)) return nullptr;
    return &region.chunks[regionIndex(address.localChunk)];
}

BlockType getRegionBlock(const Region& region, int x, int y, int z) {
    const ChunkAddress blockAddress = splitBlockPosition({x, y, z});
    const RegionAddress regionAddress = splitChunkPosition(blockAddress.chunk);
    if (!samePosition(regionAddress.region, region.position)) {
        return BlockType::Air;
    }
    const Chunk& chunk = region.chunks[regionIndex(regionAddress.localChunk)];
    return getChunkBlock(chunk, blockAddress.local.x, blockAddress.local.y, blockAddress.local.z);
}

bool setRegionBlock(Region& region, int x, int y, int z, BlockType type) {
    const ChunkAddress blockAddress = splitBlockPosition({x, y, z});
    const RegionAddress regionAddress = splitChunkPosition(blockAddress.chunk);
    if (!samePosition(regionAddress.region, region.position)) {
        return false;
    }
    Chunk& chunk = region.chunks[regionIndex(regionAddress.localChunk)];
    return setChunkBlock(chunk, blockAddress.local.x, blockAddress.local.y, blockAddress.local.z, type);
}

std::size_t countRegionBlocks(const Region& region) {
    std::size_t count = 0;
    for (const Chunk& chunk : region.chunks) {
        count += countChunkBlocks(chunk);
    }
    return count;
}
