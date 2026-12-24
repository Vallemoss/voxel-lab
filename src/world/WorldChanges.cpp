// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "WorldChanges.hpp"
#include "Region.hpp"
#include <limits>

namespace {

// Queue only whole chunks inside the block-coordinate domain used by Surface
bool validChunkAxis(long long coordinate) {
    const long long origin = coordinate * ChunkSize;
    return origin >= std::numeric_limits<int>::min()
        && origin + ChunkSize - 1 <= std::numeric_limits<int>::max();
}

void markChunk(WorldChanges& changes, long long x, long long y, long long z) {
    if (validChunkAxis(x) && validChunkAxis(y) && validChunkAxis(z)) {
        changes.chunks.insert({static_cast<int>(x), static_cast<int>(y), static_cast<int>(z)});
    }
}

} // namespace

// Only face neighbors can change coverage for full opaque unit cubes
void markBlockChanged(WorldChanges& changes, const GridPosition& block) {
    const ChunkAddress address = splitBlockPosition(block);
    const long long x = address.chunk.x, y = address.chunk.y, z = address.chunk.z;
    markChunk(changes, x, y, z);
    if (address.local.x == 0) markChunk(changes, x - 1, y, z);
    if (address.local.x == ChunkSize - 1) markChunk(changes, x + 1, y, z);
    if (address.local.y == 0) markChunk(changes, x, y - 1, z);
    if (address.local.y == ChunkSize - 1) markChunk(changes, x, y + 1, z);
    if (address.local.z == 0) markChunk(changes, x, y, z - 1);
    if (address.local.z == ChunkSize - 1) markChunk(changes, x, y, z + 1);
}

// Region volume plus its six face-adjacent slabs; no diagonal halo
void markRegionChanged(WorldChanges& changes, const GridPosition& region) {
    const long long baseX = static_cast<long long>(region.x) * RegionWidth;
    const long long baseY = static_cast<long long>(region.y) * RegionHeight;
    const long long baseZ = static_cast<long long>(region.z) * RegionDepth;
    for (int y = -1; y <= RegionHeight; ++y) {
        for (int z = -1; z <= RegionDepth; ++z) {
            for (int x = -1; x <= RegionWidth; ++x) {
                const int outsideAxes = static_cast<int>(x < 0 || x >= RegionWidth)
                    + static_cast<int>(y < 0 || y >= RegionHeight)
                    + static_cast<int>(z < 0 || z >= RegionDepth);
                if (outsideAxes <= 1) markChunk(changes, baseX + x, baseY + y, baseZ + z);
            }
        }
    }
}