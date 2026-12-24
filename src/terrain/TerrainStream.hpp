// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_TERRAIN_STREAM_HPP
#define VOXEL_LAB_TERRAIN_STREAM_HPP

#include "TerrainRegions.hpp"
#include "player/PlayerBody.hpp"
#include <optional>

inline constexpr int TerrainRegionSide = RegionWidth * ChunkSize;
inline constexpr double TerrainShiftThreshold = TerrainRegionSide / 2.0 + 2.0;

struct TerrainStream {
    TerrainRegionSet regions;
    // The window covers X/Z regions [center-1, center] and Y regions [0, 1].
    GridPosition center{};
    std::optional<GridPosition> blockedTarget;

    explicit TerrainStream(const TerrainSettings& settings = {}) : regions(settings) {}
};

enum class StreamStatus {
    Stable,
    Updated,
    CacheFull,
    PendingWorkLimit,
    UnsafePlayer,
    NoSpawn,
    AllocationFailed,
    InvalidTerrain
};

// Startup and R use the same transactional search in the origin window.
StreamStatus resetTerrainStream(TerrainStream& stream, PlayerBody& player);
// Call after physics and before the visual eye, editing and mesh synchronization.
StreamStatus followTerrainPlayer(TerrainStream& stream, const PlayerBody& player);
const char* streamStatusName(StreamStatus status);

#endif
