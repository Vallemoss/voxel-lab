// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_WORLD_CHANGES_HPP
#define VOXEL_LAB_WORLD_CHANGES_HPP

#include "Coordinates.hpp"
#include <array>
#include <set>

using ChunkKey = std::array<int, 3>;

// Deduplicated pending work; one renderer acknowledges it after a successful sync
struct WorldChanges {
    std::set<ChunkKey> chunks;
};

void markBlockChanged(WorldChanges& changes, const GridPosition& block);
void markRegionChanged(WorldChanges& changes, const GridPosition& region);

#endif