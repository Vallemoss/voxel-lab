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
    // X/Z cover [center-1,center]. Y covers [center.y,center.y+1]. Legacy profiles keep Y=0.
    GridPosition center{};
    std::optional<GridPosition> blockedTarget;

    explicit TerrainStream(const TerrainSettings& settings = {}) : regions(settings) {}
};

enum class StreamStatus {
    Stable,
    Preparing,
    Ready,
    Updated,
    CacheFull,
    PendingWorkLimit,
    UnsafePlayer,
    NoSpawn,
    MeshFailed,
    AllocationFailed,
    InvalidTerrain
};

// A private snapshot. The owner drops it on edits, reset or a changed destination.
struct TerrainTransition {
    TerrainRegionSet next;
    GridPosition target;
    decltype(TerrainRegionSet::inactive) outgoing;
    std::optional<RegionKey> lastChecked;
    enum class Phase { Snapshot, Activate, TrimOld, TrimOutgoing, Complete } phase = Phase::Snapshot;
    int slot = 0;

    TerrainTransition(const TerrainStream& stream, GridPosition destination)
        : next(stream.regions.settings), target(destination) {}
};

// Each step stages the snapshot, activates one region or checks one eviction candidate.
// Predict within the current known window; publication still validates the actual body.
PlayerBody terrainLookaheadPlayer(const TerrainStream&,const PlayerBody&,const CollisionVector& velocity);
StreamStatus terrainDestination(TerrainStream& stream, const PlayerBody& player, GridPosition& target);
StreamStatus prepareTerrainStep(const TerrainStream& stream, TerrainTransition& transition, double* generation=nullptr);
bool terrainBodyFits(const World& world, const PlayerBody& player);
// Final non-allocating swap after validation. The caller owns mesh synchronization.
void publishTerrain(TerrainStream& stream, TerrainTransition& transition) noexcept;

// Startup and R use the same transactional search in the origin window.
StreamStatus resetTerrainStream(TerrainStream& stream, PlayerBody& player);
// Synchronous reference for CPU tests and tools.
StreamStatus followTerrainPlayer(TerrainStream& stream, const PlayerBody& player);
const char* streamStatusName(StreamStatus status);

#endif
