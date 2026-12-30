// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainChunk.hpp"
#include "ViewDistance.hpp"
#include <cstdint>
#include <algorithm>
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

    // Check the coordinates first, even if this chunk consists entirely of air.
    if (origin.y > (isLandscapeTerrain(settings.profile)?(settings.profile==TerrainProfile::GeologyV3?WorldMaximumY:std::max(settings.maximumSurfaceY,SeaLevelY)):settings.maximumSurfaceY) || origin.y + (ChunkSize-1) < (hasSignedTerrain(settings.profile)?WorldMinimumY:0)) {
        output = Chunk{};
        return TerrainChunkStatus::Ready;
    }
    Chunk candidate;
    TerrainColumn column;
    for (int z=0; z<ChunkSize; ++z) for (int x=0; x<ChunkSize; ++x) {
        if (!sampleTerrainColumn(settings,{origin.x+x,origin.y,origin.z+z},column))
            return TerrainChunkStatus::InvalidSettings;
        for (int y=0; y<ChunkSize; ++y)
            candidate.blocks[x + ChunkSize*(z + ChunkSize*y)] = column[y];
    }
    output=candidate;
    return TerrainChunkStatus::Ready;
}
