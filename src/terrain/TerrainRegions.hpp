// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_TERRAIN_REGIONS_HPP
#define VOXEL_LAB_TERRAIN_REGIONS_HPP

#include "TerrainChunk.hpp"
#include "ViewDistance.hpp"
#include "world/World.hpp"

#include <cstddef>
#include <map>

inline constexpr std::size_t TerrainInactiveRegionLimit = 8;
inline constexpr std::size_t TerrainRegionPendingChunkLimit = 512;

// One thread owns the set. Use these lifecycle functions, not direct region insertion/removal.
// Block edits still use the tracked World APIs on active; cached data is not queryable there.
struct TerrainRegionSet {
    const TerrainSettings settings;
    const std::size_t inactiveLimit;
    World active;
    std::map<RegionKey, Region> inactive;

    explicit TerrainRegionSet(const TerrainSettings& initialSettings = {}) : settings(initialSettings),inactiveLimit(initialSettings.profile==TerrainProfile::Reaches?32:TerrainInactiveRegionLimit) {
        if(settings.profile==TerrainProfile::Reaches){active.minimumY=WorldMinimumY;active.maximumY=WorldMaximumY;}
    }
    TerrainRegionSet(const TerrainRegionSet&) = delete;
    TerrainRegionSet& operator=(const TerrainRegionSet&) = delete;
};

enum class TerrainRegionStatus {
    Generated,
    Restored,
    AlreadyActive,
    Deactivated,
    DiscardedUnchanged,
    NotActive,
    NotCached,
    EditedRegion,
    ActiveLimit,
    InactiveLimit,
    PendingWorkLimit,
    InvalidSettings,
    CoordinateOutOfRange,
    InvalidState,
    AllocationFailed
};

// Generate once or restore the cached node. Normal refusals/allocation failure preserve all state.
TerrainRegionStatus activateTerrainRegion(TerrainRegionSet& regions, const GridPosition& position);
// Retain the complete region, including edits; cache exhaustion refuses the operation.
TerrainRegionStatus deactivateTerrainRegion(TerrainRegionSet& regions, const GridPosition& position);
// Only inactive data identical to this set's original generation may be discarded.
TerrainRegionStatus discardUnchangedTerrainRegion(TerrainRegionSet& regions, const GridPosition& position);

// Timed variants preserve the ordinary API and its function-pointer signatures.
TerrainRegionStatus activateTerrainRegionTimed(TerrainRegionSet&, const GridPosition&, double* generation);
TerrainRegionStatus discardUnchangedTerrainRegionTimed(TerrainRegionSet&, const GridPosition&, double* generation);

#endif
