// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainStream.hpp"
#include "TerrainScene.hpp"

#include <cmath>
#include <new>

namespace {
static_assert(RegionWidth == RegionDepth && WorldRegionLimit >= 8 && TerrainInactiveRegionLimit >= 8);
using RegionMap = decltype(TerrainRegionSet::inactive);
using RegionStatus = TerrainRegionStatus;

bool inside(const GridPosition& center, const GridPosition& region) {
    return region.x >= center.x - 1 && region.x <= center.x && region.z >= center.z - 1 &&
           region.z <= center.z && region.y >= 0 && region.y <= 1;
}

StreamStatus failure(RegionStatus status) {
    if (status == RegionStatus::AllocationFailed) {
        return StreamStatus::AllocationFailed;
    }
    if (status == RegionStatus::PendingWorkLimit) {
        return StreamStatus::PendingWorkLimit;
    }
    return StreamStatus::InvalidTerrain;
}

// Try old entries first. Recheck the outgoing batch only if the old cache has too many edits.
StreamStatus trimCache(TerrainRegionSet& next, std::size_t otherCount) {
    auto it = next.inactive.begin();
    while (next.inactive.size() + otherCount > TerrainInactiveRegionLimit && it != next.inactive.end()) {
        const auto position = it->second.position;
        ++it;
        const auto status = discardUnchangedTerrainRegion(next, position);
        if (status != RegionStatus::DiscardedUnchanged && status != RegionStatus::EditedRegion) {
            return failure(status);
        }
    }
    return StreamStatus::Updated;
}

// Only a shift stages copies. The live World stays available until every operation succeeds.
StreamStatus stageWindow(const TerrainRegionSet& live, const GridPosition& center, TerrainRegionSet& next) {
    next.active.regions = live.active.regions;
    next.active.changes = live.active.changes;
    for (const auto& [key, region] : live.active.regions) {
        if (inside(center, region.position)) {
            continue;
        }
        const auto status = deactivateTerrainRegion(next, region.position);
        if (status != RegionStatus::Deactivated) {
            return failure(status);
        }
    }

    // Separate outgoing nodes so even a full cache can exchange edited regions.
    RegionMap outgoing;
    outgoing.swap(next.inactive);
    next.inactive = live.inactive;
    for (int z = center.z - 1; z <= center.z; ++z) {
        for (int x = center.x - 1; x <= center.x; ++x) {
            for (int y = 0; y <= 1; ++y) {
                const auto status = activateTerrainRegion(next, {x, y, z});
                if (status != RegionStatus::AlreadyActive && status != RegionStatus::Generated &&
                    status != RegionStatus::Restored) {
                    return failure(status);
                }
            }
        }
    }

    auto status = trimCache(next, outgoing.size());
    if (status != StreamStatus::Updated) {
        return status;
    }
    if (next.inactive.size() + outgoing.size() > TerrainInactiveRegionLimit) {
        outgoing.swap(next.inactive);
        status = trimCache(next, outgoing.size());
        if (status != StreamStatus::Updated) {
            return status;
        }
    }
    if (next.inactive.size() + outgoing.size() > TerrainInactiveRegionLimit) {
        return StreamStatus::CacheFull;
    }
    next.inactive.merge(outgoing);
    return outgoing.empty() ? StreamStatus::Updated : StreamStatus::InvalidTerrain;
}

StreamStatus changeWindow(TerrainStream& stream, const GridPosition& center, const PlayerBody& player,
                          PlayerBody* spawn) {
    try {
        TerrainRegionSet next(stream.regions.settings);
        const auto result = stageWindow(stream.regions, center, next);
        if (result != StreamStatus::Updated) {
            return result;
        }

        PlayerBody candidate = player;
        if (spawn) {
            if (trySpawnTerrainPlayer(next.active, candidate).status != TerrainSpawnStatus::Placed) {
                return StreamStatus::NoSpawn;
            }
        } else {
            Aabb bounds;
            if (!playerBounds(player, bounds) ||
                queryWorldBox(next.active, bounds).status != CollisionStatus::Clear) {
                return StreamStatus::UnsafePlayer;
            }
        }

        // Preserve the World reference held by the game loop.
        stream.regions.active.regions.swap(next.active.regions);
        stream.regions.active.changes.chunks.swap(next.active.changes.chunks);
        stream.regions.inactive.swap(next.inactive);
        stream.center = center;
        stream.blockedTarget.reset();
        if (spawn) {
            *spawn = candidate;
        }
        return StreamStatus::Updated;
    } catch (const std::bad_alloc&) {
        return StreamStatus::AllocationFailed;
    }
}

int followAxis(int center, double feet) {
    // Integer block centers put the boundary between -1 and 0 at -0.5.
    const double delta = feet + 0.5 - static_cast<double>(center) * TerrainRegionSide;
    if (delta >= TerrainShiftThreshold) {
        return center + 1;
    }
    if (delta <= -TerrainShiftThreshold) {
        return center - 1;
    }
    return center;
}
} // namespace

StreamStatus resetTerrainStream(TerrainStream& stream, PlayerBody& player) {
    if (stream.regions.active.regions.empty() || !samePosition(stream.center, {})) {
        return changeWindow(stream, {}, player, &player);
    }
    if (trySpawnTerrainPlayer(stream.regions.active, player).status != TerrainSpawnStatus::Placed) {
        return StreamStatus::NoSpawn;
    }
    stream.blockedTarget.reset();
    return StreamStatus::Updated;
}

StreamStatus followTerrainPlayer(TerrainStream& stream, const PlayerBody& player) {
    Aabb bounds;
    if (stream.regions.active.regions.empty() || !playerBounds(player, bounds)) {
        return StreamStatus::UnsafePlayer;
    }
    const GridPosition target{followAxis(stream.center.x, player.feet[0]), 0,
                              followAxis(stream.center.z, player.feet[2])};
    if (samePosition(target, stream.center)) {
        stream.blockedTarget.reset();
        return StreamStatus::Stable;
    }
    if (stream.blockedTarget && samePosition(target, *stream.blockedTarget)) {
        return StreamStatus::CacheFull;
    }
    if (queryWorldBox(stream.regions.active, bounds).status != CollisionStatus::Clear) {
        return StreamStatus::UnsafePlayer;
    }
    const auto result = changeWindow(stream, target, player, nullptr);
    if (result == StreamStatus::CacheFull) {
        stream.blockedTarget = target;
    }
    return result;
}

const char* streamStatusName(StreamStatus status) {
    switch (status) {
    case StreamStatus::Stable:
        return "stable";
    case StreamStatus::Updated:
        return "updated";
    case StreamStatus::CacheFull:
        return "edited region cache full";
    case StreamStatus::PendingWorkLimit:
        return "pending mesh limit";
    case StreamStatus::UnsafePlayer:
        return "unsafe player volume";
    case StreamStatus::NoSpawn:
        return "no safe spawn";
    case StreamStatus::AllocationFailed:
        return "allocation failed";
    default:
        return "invalid terrain";
    }
}
