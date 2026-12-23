// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainChunk.hpp"
#include <cstdint>
#include <limits>

namespace {
bool blockOrigin(int chunkCoordinate,int& origin) {
    const auto first=static_cast<std::int64_t>(chunkCoordinate)*ChunkSize;
    const auto last=first+ChunkSize-1;
    if (first<std::numeric_limits<int>::min() || last>std::numeric_limits<int>::max()) return false;
    origin=static_cast<int>(first);return true;
}
} // namespace

TerrainChunkStatus sampleTerrainChunk(const TerrainSettings& settings,
    const GridPosition& chunkPosition,Chunk& output) {
    if (!validTerrainSettings(settings)) return TerrainChunkStatus::InvalidSettings;
    GridPosition origin;
    if (!blockOrigin(chunkPosition.x,origin.x) || !blockOrigin(chunkPosition.y,origin.y)
        || !blockOrigin(chunkPosition.z,origin.z)) return TerrainChunkStatus::CoordinateOutOfRange;

    Chunk candidate;
    for (int z=0;z<ChunkSize;++z)for (int x=0;x<ChunkSize;++x) {
        int height=0;
        if (!sampleTerrainHeight(settings,origin.x+x,origin.z+z,height))
            return TerrainChunkStatus::InvalidSettings;
        for (int y=0;y<ChunkSize;++y) {
            const int globalY=origin.y+y;
            const auto type=globalY<0 || globalY>height ? BlockType::Air
                : globalY==height ? BlockType::Grass : BlockType::Dirt;
            // Initial local storage only: X varies first, then Z, then Y.
            const auto index=static_cast<std::size_t>(x)+static_cast<std::size_t>(ChunkSize)
                *(static_cast<std::size_t>(z)+static_cast<std::size_t>(ChunkSize)*y);
            candidate.blocks[index]=type;
        }
    }
    output=candidate;
    return TerrainChunkStatus::Ready;
}