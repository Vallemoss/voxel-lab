// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainStream.hpp"
#include "TerrainScene.hpp"

#include <limits>
#include <algorithm>
#include <cmath>
#include <new>

namespace {
static_assert(RegionWidth == RegionDepth && WorldRegionLimit >= 8 && TerrainInactiveRegionLimit >= 8);
using Phase = TerrainTransition::Phase;
using RegionStatus = TerrainRegionStatus;

bool inside(const GridPosition& center, const GridPosition& region) {
    return region.x >= center.x - 1 && region.x <= center.x && region.z >= center.z - 1 &&
           region.z <= center.z && region.y >= center.y && region.y <= center.y+1;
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

// Snapshot once. Departing nodes stay separate until cached destinations are restored.
StreamStatus step(const TerrainStream& stream, TerrainTransition& job, double* generation) {
    auto& next = job.next;
    if (job.phase == Phase::Complete) {
        return StreamStatus::Ready;
    }
    if (job.phase == Phase::Snapshot) {
        constexpr int bound = std::numeric_limits<int>::max() / TerrainRegionSide;
        if ((hasSignedTerrain(next.settings.profile) ? (job.target.y < -8 || job.target.y > 7) : job.target.y != 0) || job.target.x < -bound || job.target.x > bound || job.target.z < -bound ||
            job.target.z > bound) {
            return StreamStatus::InvalidTerrain;
        }
        next.active.regions = stream.regions.active.regions;
        next.active.changes = stream.regions.active.changes;
        for (const auto& [key, region] : stream.regions.active.regions) {
            if (inside(job.target, region.position)) {
                continue;
            }
            const auto status = deactivateTerrainRegion(next, region.position);
            if (status != RegionStatus::Deactivated) {
                return failure(status);
            }
        }
        job.outgoing.swap(next.inactive);
        next.inactive = stream.regions.inactive;
        job.phase = Phase::Activate;
        return StreamStatus::Preparing;
    }
    // Y varies first, then X and Z. Retained regions need no generation.
    while (job.slot < 8) {
        const int i = job.slot++;
        const GridPosition position{job.target.x - 1 + (i / 2) % 2, job.target.y+i % 2, job.target.z - 1 + i / 4};
        const auto status = activateTerrainRegionTimed(next, position, generation);
        if (status == RegionStatus::AlreadyActive) {
            continue;
        }
        if (status != RegionStatus::Generated && status != RegionStatus::Restored) {
            return failure(status);
        }
        return StreamStatus::Preparing;
    }

    if (job.phase == Phase::Activate) {
        job.phase = Phase::TrimOld;
    }
    while (next.inactive.size() + job.outgoing.size() > next.inactiveLimit) {
        auto it = job.lastChecked ? next.inactive.upper_bound(*job.lastChecked) : next.inactive.begin();
        if (it == next.inactive.end()) {
            if (job.phase == Phase::TrimOutgoing) {
                return StreamStatus::CacheFull;
            }
            job.outgoing.swap(next.inactive);
            job.lastChecked.reset();
            job.phase = Phase::TrimOutgoing;
            continue;
        }
        job.lastChecked = it->first;
        const auto position = it->second.position;
        const auto status = discardUnchangedTerrainRegionTimed(next, position, generation);
        if (status != RegionStatus::DiscardedUnchanged && status != RegionStatus::EditedRegion) {
            return failure(status);
        }
        return StreamStatus::Preparing;
    }
    next.inactive.merge(job.outgoing);
    if (!job.outgoing.empty()) {
        return StreamStatus::InvalidTerrain;
    }
    job.phase = Phase::Complete;
    return StreamStatus::Ready;
}

// Startup, explicit resets and the synchronous reference share the same state machine.
StreamStatus changeWindow(TerrainStream& stream, const GridPosition& center, const PlayerBody& player,
                          PlayerBody* spawn) {
    TerrainTransition job(stream, center);
    StreamStatus status;
    do {
        status = prepareTerrainStep(stream, job);
    } while (status == StreamStatus::Preparing);
    if (status != StreamStatus::Ready) {
        return status;
    }
    PlayerBody candidate = player;
    if (spawn) {
        if (trySpawnTerrainPlayer(job.next.active, candidate).status != TerrainSpawnStatus::Placed) {
            return StreamStatus::NoSpawn;
        }
    } else if (!terrainBodyFits(job.next.active, player)) {
        return StreamStatus::UnsafePlayer;
    }
    publishTerrain(stream, job);
    if (spawn) {
        *spawn = candidate;
    }
    return StreamStatus::Updated;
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

StreamStatus prepareTerrainStep(const TerrainStream& stream, TerrainTransition& job, double* generation) {
    try {
        return step(stream, job, generation);
    } catch (const std::bad_alloc&) {
        return StreamStatus::AllocationFailed;
    }
}

bool terrainBodyFits(const World& world, const PlayerBody& player) {
    Aabb bounds;
    return playerBounds(player, bounds) && queryWorldBox(world, bounds).status == CollisionStatus::Clear;
}

void publishTerrain(TerrainStream& stream, TerrainTransition& job) noexcept {
    stream.regions.active.regions.swap(job.next.active.regions);
    stream.regions.active.changes.chunks.swap(job.next.active.changes.chunks);
    stream.regions.inactive.swap(job.next.inactive);
    stream.center = job.target;
    stream.blockedTarget.reset();
}

StreamStatus resetTerrainStream(TerrainStream& stream, PlayerBody& player) {
    const GridPosition origin{0,terrainOriginLowerRegion(stream.regions.settings),0};
    if (stream.regions.active.regions.empty() || !samePosition(stream.center, origin)) {
        return changeWindow(stream, origin, player, &player);
    }
    if (trySpawnTerrainPlayer(stream.regions.active, player).status != TerrainSpawnStatus::Placed) {
        return StreamStatus::NoSpawn;
    }
    stream.blockedTarget.reset();
    return StreamStatus::Updated;
}

PlayerBody terrainLookaheadPlayer(const TerrainStream& stream,const PlayerBody& player,const CollisionVector& velocity) {
    PlayerBody predicted=player;
    if(!hasSignedTerrain(stream.regions.settings.profile))return predicted;
    for(double v:velocity)if(!std::isfinite(v))return predicted;
    const double low[3]={(stream.center.x-1.0)*32-.5,stream.center.y*32.0-.5,(stream.center.z-1.0)*32-.5};
    for(int a=0;a<3;++a){const double inset=a==1?0:player.width*.5;
        predicted.feet[a]=std::clamp(player.feet[a]+velocity[a],low[a]+inset+.01,
            low[a]+64-(a==1?player.height:inset)-.01);
    }
    return predicted;
}

StreamStatus terrainDestination(TerrainStream& stream, const PlayerBody& player, GridPosition& target) {
    Aabb bounds;
    if (stream.regions.active.regions.empty() || !playerBounds(player, bounds)) {
        return StreamStatus::UnsafePlayer;
    }
    const int lowerY=hasSignedTerrain(stream.regions.settings.profile) ? std::clamp(followAxis(stream.center.y+1,player.feet[1])-1,-8,7) : 0;
    target = {followAxis(stream.center.x, player.feet[0]), lowerY, followAxis(stream.center.z, player.feet[2])};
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
    return StreamStatus::Preparing;
}

StreamStatus followTerrainPlayer(TerrainStream& stream, const PlayerBody& player) {
    GridPosition target;
    const auto status = terrainDestination(stream, player, target);
    if (status != StreamStatus::Preparing) {
        return status;
    }
    const auto result = changeWindow(stream, target, player, nullptr);
    if (result == StreamStatus::CacheFull) {
        stream.blockedTarget = target;
    }
    return result;
}

const char* streamStatusName(StreamStatus status) {
    switch (status) {
    case StreamStatus::Preparing:
        return "preparing terrain";
    case StreamStatus::Ready:
        return "preparing meshes";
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
    case StreamStatus::MeshFailed:
        return "mesh staging failed";
    case StreamStatus::AllocationFailed:
        return "allocation failed";
    default:
        return "invalid terrain";
    }
}
