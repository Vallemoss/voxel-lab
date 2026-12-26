// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainRegions.hpp"
#include "diagnostics/LoadingTimings.hpp"
#include <cstdint>
#include <limits>
#include <new>
#include <optional>
#include <utility>

namespace {
using RegionMap = std::map<RegionKey, Region>;
RegionKey keyOf(const GridPosition& position) {
    return {position.x, position.y, position.z};
}

bool validRegionAxis(int coordinate, int chunks) {
    const auto first = static_cast<std::int64_t>(coordinate) * chunks * ChunkSize;
    const auto last = first + static_cast<std::int64_t>(chunks) * ChunkSize - 1;
    return first >= std::numeric_limits<int>::min() && last <= std::numeric_limits<int>::max();
}

bool validRegionPosition(const GridPosition& position) {
    return validRegionAxis(position.x, RegionWidth) && validRegionAxis(position.y, RegionHeight) &&
           validRegionAxis(position.z, RegionDepth);
}

bool validState(const TerrainRegionSet& regions) {
    if (regions.active.regions.size() > WorldRegionLimit ||
        regions.inactive.size() > regions.inactiveLimit) {
        return false;
    }
    for (const auto& [key, region] : regions.active.regions) {
        if (key != keyOf(region.position) || !validRegionPosition(region.position) ||
            regions.inactive.contains(key)) {
            return false;
        }
    }
    for (const auto& [key, region] : regions.inactive) {
        if (key != keyOf(region.position) || !validRegionPosition(region.position)) {
            return false;
        }
    }
    return true;
}

std::optional<TerrainRegionStatus> validationError(const TerrainRegionSet& regions,
                                                   const GridPosition& position) {
    if (!validTerrainSettings(regions.settings)) {
        return TerrainRegionStatus::InvalidSettings;
    }
    if (!validState(regions)) {
        return TerrainRegionStatus::InvalidState;
    }
    if (!validRegionPosition(position)) {
        return TerrainRegionStatus::CoordinateOutOfRange;
    }
    return std::nullopt;
}

bool prepareChanges(const World& world, const GridPosition& position, WorldChanges& next) {
    if (world.changes.chunks.size() > TerrainRegionPendingChunkLimit) {
        return false;
    }
    next = world.changes;
    markRegionChanged(next, position);
    return next.chunks.size() <= TerrainRegionPendingChunkLimit;
}

// The caller has validated the entire block range of this region.
bool generateRegion(const TerrainSettings& settings, const GridPosition& position, Region& candidate, double* generation) {
    ScopedHostTime timer(generation);
    candidate.position = position;
    if(hasSignedTerrain(settings.profile)){
        constexpr int width=RegionWidth*ChunkSize,height=RegionHeight*ChunkSize,depth=RegionDepth*ChunkSize;
        const int originX=position.x*width,originY=position.y*height,originZ=position.z*depth;
        for(int z=0;z<depth;++z)for(int x=0;x<width;++x){
            std::array<BlockType,height> column;
            if(!sampleTerrainRange(settings,originX+x,originZ+z,originY,column))return false;
            for(int y=0;y<height;++y){
                const std::size_t chunk=x/ChunkSize+RegionWidth*(z/ChunkSize+RegionDepth*(y/ChunkSize));
                candidate.chunks[chunk].blocks[x%ChunkSize+ChunkSize*(z%ChunkSize+ChunkSize*(y%ChunkSize))]=column[y];
            }
        }
        return true;
    }
    // Region storage advances along X first, then Z, then Y.
    std::size_t index = 0;
    for (int y = 0; y < RegionHeight; ++y) {
        for (int z = 0; z < RegionDepth; ++z) {
            for (int x = 0; x < RegionWidth; ++x) {
                const GridPosition chunk{
                    static_cast<int>(static_cast<std::int64_t>(position.x) * RegionWidth + x),
                    static_cast<int>(static_cast<std::int64_t>(position.y) * RegionHeight + y),
                    static_cast<int>(static_cast<std::int64_t>(position.z) * RegionDepth + z)};
                if (sampleTerrainChunk(settings, chunk, candidate.chunks[index++]) !=
                    TerrainChunkStatus::Ready) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool sameContent(const Region& first, const Region& second) {
    if (!samePosition(first.position, second.position)) {
        return false;
    }
    for (std::size_t i = 0; i < RegionChunkCount; ++i) {
        if (first.chunks[i].blocks != second.chunks[i].blocks) {
            return false;
        }
    }
    return true;
}
} // namespace

TerrainRegionStatus activateTerrainRegionTimed(TerrainRegionSet& regions, const GridPosition& position, double* generation) {
    if (const auto error = validationError(regions, position)) {
        return *error;
    }
    const auto key = keyOf(position);
    if (regions.active.regions.contains(key)) {
        return TerrainRegionStatus::AlreadyActive;
    }
    if (regions.active.regions.size() >= WorldRegionLimit) {
        return TerrainRegionStatus::ActiveLimit;
    }
    try {
        // All allocating notification work precedes any ownership transfer.
        WorldChanges next;
        if (!prepareChanges(regions.active, position, next)) {
            return TerrainRegionStatus::PendingWorkLimit;
        }
        const auto cached = regions.inactive.find(key);
        if (cached != regions.inactive.end()) {
            auto node = regions.inactive.extract(cached);
            auto inserted = regions.active.regions.insert(std::move(node));
            if (!inserted.inserted) {
                regions.inactive.insert(std::move(inserted.node));
                return TerrainRegionStatus::InvalidState;
            }
            regions.active.changes.chunks.swap(next.chunks);
            return TerrainRegionStatus::Restored;
        }

        // Construct a large region in a private map node, not on the stack or in active storage.
        RegionMap prepared;
        auto entry = prepared.try_emplace(key).first;
        if (!generateRegion(regions.settings, position, entry->second,generation)) {
            return TerrainRegionStatus::CoordinateOutOfRange;
        }
        auto node = prepared.extract(entry);
        const auto inserted = regions.active.regions.insert(std::move(node));
        if (!inserted.inserted) {
            return TerrainRegionStatus::InvalidState;
        }
        regions.active.changes.chunks.swap(next.chunks);
        return TerrainRegionStatus::Generated;
    } catch (const std::bad_alloc&) {
        return TerrainRegionStatus::AllocationFailed;
    }
}

TerrainRegionStatus deactivateTerrainRegion(TerrainRegionSet& regions, const GridPosition& position) {
    if (const auto error = validationError(regions, position)) {
        return *error;
    }
    const auto found = regions.active.regions.find(keyOf(position));
    if (found == regions.active.regions.end()) {
        return TerrainRegionStatus::NotActive;
    }
    if (regions.inactive.size() >= regions.inactiveLimit) {
        return TerrainRegionStatus::InactiveLimit;
    }
    try {
        WorldChanges next;
        if (!prepareChanges(regions.active, position, next)) {
            return TerrainRegionStatus::PendingWorkLimit;
        }
        auto node = regions.active.regions.extract(found);
        auto inserted = regions.inactive.insert(std::move(node));
        if (!inserted.inserted) {
            regions.active.regions.insert(std::move(inserted.node));
            return TerrainRegionStatus::InvalidState;
        }
        regions.active.changes.chunks.swap(next.chunks);
        return TerrainRegionStatus::Deactivated;
    } catch (const std::bad_alloc&) {
        return TerrainRegionStatus::AllocationFailed;
    }
}

TerrainRegionStatus discardUnchangedTerrainRegionTimed(TerrainRegionSet& regions, const GridPosition& position, double* generation) {
    if (const auto error = validationError(regions, position)) {
        return *error;
    }
    const auto key = keyOf(position);
    const auto found = regions.inactive.find(key);
    if (found == regions.inactive.end()) {
        return TerrainRegionStatus::NotCached;
    }
    try {
        RegionMap prepared;
        auto entry = prepared.try_emplace(key).first;
        if (!generateRegion(regions.settings, position, entry->second,generation)) {
            return TerrainRegionStatus::CoordinateOutOfRange;
        }
        if (!sameContent(found->second, entry->second)) {
            return TerrainRegionStatus::EditedRegion;
        }
        regions.inactive.erase(found);
        return TerrainRegionStatus::DiscardedUnchanged;
    } catch (const std::bad_alloc&) {
        return TerrainRegionStatus::AllocationFailed;
    }
}

TerrainRegionStatus activateTerrainRegion(TerrainRegionSet& regions, const GridPosition& position) {
    return activateTerrainRegionTimed(regions,position,nullptr);
}
TerrainRegionStatus discardUnchangedTerrainRegion(TerrainRegionSet& regions, const GridPosition& position) {
    return discardUnchangedTerrainRegionTimed(regions,position,nullptr);
}
