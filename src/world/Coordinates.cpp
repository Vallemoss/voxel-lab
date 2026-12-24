// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Coordinates.hpp"
#include "Chunk.hpp"
#include "Region.hpp"

namespace {

struct AxisAddress {
    int group;
    int local;
};

// Sizes are positive constants; correct truncation toward zero for negatives
AxisAddress splitAxis(int coordinate, int size) {
    int group = coordinate / size;
    int local = coordinate % size;
    if (local < 0) {
        --group;
        local += size;
    }
    return {group, local};
}

} // namespace

bool samePosition(const GridPosition& first, const GridPosition& second) {
    return first.x == second.x && first.y == second.y && first.z == second.z;
}

ChunkAddress splitBlockPosition(const GridPosition& block) {
    const AxisAddress x = splitAxis(block.x, ChunkSize);
    const AxisAddress y = splitAxis(block.y, ChunkSize);
    const AxisAddress z = splitAxis(block.z, ChunkSize);
    return {{x.group, y.group, z.group}, {x.local, y.local, z.local}};
}

RegionAddress splitChunkPosition(const GridPosition& chunk) {
    const AxisAddress x = splitAxis(chunk.x, RegionWidth);
    const AxisAddress y = splitAxis(chunk.y, RegionHeight);
    const AxisAddress z = splitAxis(chunk.z, RegionDepth);
    return {{x.group, y.group, z.group}, {x.local, y.local, z.local}};
}