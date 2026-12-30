// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/TerrainRegions.hpp"
#include "render/geometry/Mesh.hpp"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>

#ifdef NDEBUG
#error "Terrain region tests require active assertions"
#endif

// Allocation failure injection belongs only to this test executable.
namespace AllocationProbe {
bool enabled = false;
std::size_t remaining = 0;
struct Scope {
    explicit Scope(std::size_t budget) {
        remaining = budget;
        enabled = true;
    }
    ~Scope() {
        enabled = false;
    }
};
} // namespace AllocationProbe
void* operator new(std::size_t size) {
    if (AllocationProbe::enabled) {
        if (AllocationProbe::remaining == 0) {
            throw std::bad_alloc();
        }
        --AllocationProbe::remaining;
    }
    if (void* memory = std::malloc(size == 0 ? 1 : size)) {
        return memory;
    }
    throw std::bad_alloc();
}

void operator delete(void* memory) noexcept {
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept {
    std::free(memory);
}

namespace {
using Status = TerrainRegionStatus;
using RegionMap = std::map<RegionKey, Region>;
struct Snapshot {
    RegionMap active, inactive;
    std::set<ChunkKey> pending;
    explicit Snapshot(const TerrainRegionSet& set)
        : active(set.active.regions), inactive(set.inactive), pending(set.active.changes.chunks) {}
};
bool sameRegions(const RegionMap& first, const RegionMap& second) {
    if (first.size() != second.size()) {
        return false;
    }
    auto a = first.begin();
    auto b = second.begin();
    for (; a != first.end(); ++a, ++b) {
        if (a->first != b->first || !samePosition(a->second.position, b->second.position)) {
            return false;
        }
        for (std::size_t i = 0; i < RegionChunkCount; ++i) {
            if (a->second.chunks[i].blocks != b->second.chunks[i].blocks) {
                return false;
            }
        }
    }
    return true;
}

void unchanged(const TerrainRegionSet& set, const Snapshot& before) {
    assert(sameRegions(set.active.regions, before.active));
    assert(sameRegions(set.inactive, before.inactive));
    assert(set.active.changes.chunks == before.pending);
}

void consumeChanges(World& world) {
    // Test-only CPU consumer: process every pending key before acknowledging the batch.
    for (const auto& key : world.changes.chunks) {
        const auto mesh = buildChunkMesh(world, {key[0], key[1], key[2]});
        assert(mesh.status == SurfaceStatus::Ready || mesh.status == SurfaceStatus::RegionMissing);
    }
    world.changes.chunks.clear();
}

bool hasFace(const World& world, const GridPosition& block, FaceDirection direction) {
    const auto surface = buildChunkSurface(world, splitBlockPosition(block).chunk);
    assert(surface.status == SurfaceStatus::Ready);
    for (const auto& face : surface.faces) {
        if (samePosition(face.block, block) && face.direction == direction) {
            return true;
        }
    }
    return false;
}

void verifyLifecycleAndCells() {
    TerrainRegionSet set;
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::Generated);
    assert(set.active.regions.size() == 1 && set.inactive.empty());
    for (int y = 0; y < 32; ++y) {
        for (int z = 0; z < 32; ++z) {
            for (int x = 0; x < 32; ++x) {
                BlockType expected;
                assert(sampleTerrainBlock(set.settings, {x, y, z}, expected));
                const auto actual = queryBlock(set.active, x, y, z);
                assert(actual.status == BlockQueryStatus::Available && actual.type == expected);
            }
        }
    }
    consumeChanges(set.active);
    assert(setBlock(set.active, 3, 0, 4, BlockType::Air));
    assert(setBlock(set.active, 7, 29, 6, BlockType::Dirt));
    const auto* owner = findRegion(set.active, {0, 0, 0});
    assert(owner);
    const Snapshot edited(set);
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::AlreadyActive);
    unchanged(set, edited);
    assert(deactivateTerrainRegion(set, {0, 0, 0}) == Status::Deactivated);
    assert(queryBlock(set.active, 3, 0, 4).status == BlockQueryStatus::RegionMissing);
    assert(&set.inactive.at({0, 0, 0}) == owner);
    assert(getRegionBlock(set.inactive.at({0, 0, 0}), 3, 0, 4) == BlockType::Air);
    const Snapshot cached(set);
    assert(discardUnchangedTerrainRegion(set, {0, 0, 0}) == Status::EditedRegion);
    unchanged(set, cached);
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::Restored);
    assert(findRegion(set.active, {0, 0, 0}) == owner);
    assert(queryBlock(set.active, 3, 0, 4).type == BlockType::Air);
    assert(queryBlock(set.active, 7, 29, 6).type == BlockType::Dirt);
    assert(deactivateTerrainRegion(set, {0, 0, 0}) == Status::Deactivated);
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::Restored);
    assert(setBlock(set.active, 3, 0, 4, BlockType::Dirt));
    assert(setBlock(set.active, 7, 29, 6, BlockType::Air));
    assert(deactivateTerrainRegion(set, {0, 0, 0}) == Status::Deactivated);
    const auto pending = set.active.changes.chunks;
    assert(discardUnchangedTerrainRegion(set, {0, 0, 0}) == Status::DiscardedUnchanged);
    assert(set.inactive.empty() && set.active.changes.chunks == pending);
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::Generated);

    TerrainRegionSet negative;
    assert(activateTerrainRegion(negative, {-1, 0, -1}) == Status::Generated);
    for (int y = 0; y < 32; ++y) {
        for (int z = -32; z < 0; ++z) {
            for (int x = -32; x < 0; ++x) {
                BlockType expected;
                assert(sampleTerrainBlock(negative.settings, {x, y, z}, expected));
                assert(queryBlock(negative.active, x, y, z).type == expected);
            }
        }
    }
    assert(activateTerrainRegion(negative, {0, -1, 0}) == Status::Generated);
    assert(queryBlock(negative.active, 0, -1, 0).status == BlockQueryStatus::Available);
    assert(queryBlock(negative.active, 0, -1, 0).type == BlockType::Air);
    assert(activateTerrainRegion(negative, {0, 1, 0}) == Status::Generated);
    assert(queryBlock(negative.active, 0, 32, 0).status == BlockQueryStatus::Available);
    assert(queryBlock(negative.active, 0, 32, 0).type == BlockType::Air);
}

void verifyBorders() {
    TerrainRegionSet set({1337, 0, 0});
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::Generated);
    consumeChanges(set.active);
    assert(hasFace(set.active, {31, 0, 4}, FaceDirection::PositiveX));
    assert(activateTerrainRegion(set, {1, 0, 0}) == Status::Generated);
    assert(set.active.changes.chunks.contains({1, 0, 0})); // Existing neighbor must rebuild.
    assert(set.active.changes.chunks.contains({2, 0, 0}));
    assert(!set.active.changes.chunks.contains({1, -1, -1})); // No diagonal halo.
    assert(!hasFace(set.active, {31, 0, 4}, FaceDirection::PositiveX));
    consumeChanges(set.active);
    assert(setBlock(set.active, 32, 0, 4, BlockType::Air));
    assert(hasFace(set.active, {31, 0, 4}, FaceDirection::PositiveX));
    assert(deactivateTerrainRegion(set, {1, 0, 0}) == Status::Deactivated);
    assert(set.active.changes.chunks.contains({1, 0, 0}));
    consumeChanges(set.active);
    assert(activateTerrainRegion(set, {1, 0, 0}) == Status::Restored);
    assert(queryBlock(set.active, 32, 0, 4).type == BlockType::Air);
    assert(hasFace(set.active, {31, 0, 4}, FaceDirection::PositiveX));
    assert(setBlock(set.active, 32, 0, 4, BlockType::Grass));
    assert(!hasFace(set.active, {31, 0, 4}, FaceDirection::PositiveX));
}

void verifyBudgets() {
    TerrainRegionSet active;
    for (int i = 0; i < static_cast<int>(WorldRegionLimit); ++i) {
        assert(activateTerrainRegion(active, {i, 0, 0}) == Status::Generated);
        consumeChanges(active.active);
    }
    assert(setBlock(active.active, 0, 0, 0, BlockType::Air));
    const Snapshot full(active);
    assert(activateTerrainRegion(active, {99, 0, 0}) == Status::ActiveLimit);
    unchanged(active, full);
    assert(activateTerrainRegion(active, {0, 0, 0}) == Status::AlreadyActive);
    unchanged(active, full);

    TerrainRegionSet cache;
    for (int i = 0; i < static_cast<int>(TerrainInactiveRegionLimit); ++i) {
        assert(activateTerrainRegion(cache, {i, 0, 0}) == Status::Generated);
        assert(deactivateTerrainRegion(cache, {i, 0, 0}) == Status::Deactivated);
        consumeChanges(cache.active);
    }
    assert(activateTerrainRegion(cache, {20, 0, 0}) == Status::Generated);
    assert(setBlock(cache.active, 640, 0, 0, BlockType::Air));
    const Snapshot retained(cache);
    assert(deactivateTerrainRegion(cache, {20, 0, 0}) == Status::InactiveLimit);
    unchanged(cache, retained);
    assert(discardUnchangedTerrainRegion(cache, {0, 0, 0}) == Status::DiscardedUnchanged);
    assert(deactivateTerrainRegion(cache, {20, 0, 0}) == Status::Deactivated);
    const Snapshot dirty(cache);
    assert(discardUnchangedTerrainRegion(cache, {20, 0, 0}) == Status::EditedRegion);
    unchanged(cache, dirty);

    TerrainRegionSet pending;
    for (int i = 0; i < static_cast<int>(TerrainRegionPendingChunkLimit); ++i) {
        pending.active.changes.chunks.insert({1000 + i, 1000, 1000});
    }
    const Snapshot queued(pending);
    assert(activateTerrainRegion(pending, {0, 0, 0}) == Status::PendingWorkLimit);
    unchanged(pending, queued);
    consumeChanges(pending.active);
    assert(activateTerrainRegion(pending, {0, 0, 0}) == Status::Generated);
}

// Exhaust the cache with edits, including a change to the last cell of a region.
void verifyFullEditedCache() {
    TerrainRegionSet set;
    for (int i = 0; i < static_cast<int>(TerrainInactiveRegionLimit); ++i) {
        const GridPosition position{i, 0, 0};
        assert(activateTerrainRegion(set, position) == Status::Generated);
        assert(setBlock(set.active, i * 32 + 31, 31, 31, BlockType::Dirt));
        assert(deactivateTerrainRegion(set, position) == Status::Deactivated);
        assert(discardUnchangedTerrainRegion(set, position) == Status::EditedRegion);
    }
    for (int i = 0; i < static_cast<int>(WorldRegionLimit); ++i) {
        assert(activateTerrainRegion(set, {i, 1, 0}) == Status::Generated);
    }
    const Snapshot full(set);
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::ActiveLimit);
    assert(deactivateTerrainRegion(set, {0, 1, 0}) == Status::InactiveLimit);
    unchanged(set, full);
    assert(!setBlock(set.active, 31, 31, 31, BlockType::Air));
    unchanged(set, full);
}

void verifyPendingBoundary() {
    TerrainRegionSet set;
    // Eight owned chunks and six face slabs of four chunks each.
    constexpr std::size_t keysPerRegion = 8 + 6 * 4;
    for (std::size_t i = 0; i < TerrainRegionPendingChunkLimit - keysPerRegion; ++i) {
        set.active.changes.chunks.insert({1000 + static_cast<int>(i), 0, 0});
    }
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::Generated);
    assert(set.active.changes.chunks.size() == TerrainRegionPendingChunkLimit);
    // A repeated notification for the same region needs no additional keys.
    assert(deactivateTerrainRegion(set, {0, 0, 0}) == Status::Deactivated);
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::Restored);
    const Snapshot full(set);
    assert(activateTerrainRegion(set, {1, 0, 0}) == Status::PendingWorkLimit);
    unchanged(set, full);
    consumeChanges(set.active);
    assert(activateTerrainRegion(set, {1, 0, 0}) == Status::Generated);
}

void verifyInvalidInput() {
    TerrainRegionSet invalid({1337, -1, 20});
    const Snapshot bad(invalid);
    assert(activateTerrainRegion(invalid, {0, 0, 0}) == Status::InvalidSettings);
    unchanged(invalid, bad);
    TerrainRegionSet set;
    const Snapshot empty(set);
    assert(deactivateTerrainRegion(set, {0, 0, 0}) == Status::NotActive);
    unchanged(set, empty);
    assert(discardUnchangedTerrainRegion(set, {0, 0, 0}) == Status::NotCached);
    unchanged(set, empty);
    assert(activateTerrainRegion(set, {std::numeric_limits<int>::max(), 0, 0}) == Status::CoordinateOutOfRange);
    unchanged(set, empty);
    const int minimum = std::numeric_limits<int>::min() / (RegionWidth * ChunkSize);
    const int maximum = std::numeric_limits<int>::max() / (RegionWidth * ChunkSize);
    assert(activateTerrainRegion(set, {minimum, 0, 0}) == Status::Generated);
    assert(queryBlock(set.active, std::numeric_limits<int>::min(), 0, 0).status == BlockQueryStatus::Available);
    assert(activateTerrainRegion(set, {maximum, 0, 0}) == Status::Generated);
    assert(queryBlock(set.active, std::numeric_limits<int>::max(), 0, 0).status == BlockQueryStatus::Available);
    const Snapshot edge(set);
    assert(activateTerrainRegion(set, {minimum - 1, 0, 0}) == Status::CoordinateOutOfRange);
    unchanged(set, edge);
    assert(activateTerrainRegion(set, {maximum + 1, 0, 0}) == Status::CoordinateOutOfRange);
    unchanged(set, edge);
    set.active.regions.begin()->second.position = {123, 0, 0};
    const Snapshot corrupt(set);
    assert(activateTerrainRegion(set, {0, 0, 0}) == Status::InvalidState);
    unchanged(set, corrupt);
}

using RegionOperation = Status (*)(TerrainRegionSet&, const GridPosition&);
void failEveryAllocation(TerrainRegionSet& set, const GridPosition& position, RegionOperation operation,
                         Status expected) {
    const Snapshot before(set);
    bool failed = false, succeeded = false;
    for (std::size_t budget = 0; budget < 1024; ++budget) {
        Status result;
        {
            AllocationProbe::Scope fail(budget);
            result = operation(set, position);
        }
        if (result == Status::AllocationFailed) {
            failed = true;
            unchanged(set, before);
        } else {
            assert(result == expected);
            succeeded = true;
            break;
        }
    }
    assert(failed && succeeded);
}

void verifyAllocationFailures() {
    TerrainRegionSet fresh;
    assert(activateTerrainRegion(fresh, {0, 0, 0}) == Status::Generated);
    assert(setBlock(fresh.active, 0, 0, 0, BlockType::Air));
    failEveryAllocation(fresh, {1, 0, 0}, activateTerrainRegion, Status::Generated);
    failEveryAllocation(fresh, {0, 0, 0}, deactivateTerrainRegion, Status::Deactivated);
    failEveryAllocation(fresh, {0, 0, 0}, activateTerrainRegion, Status::Restored);
    assert(queryBlock(fresh.active, 0, 0, 0).type == BlockType::Air);
    TerrainRegionSet clean;
    assert(activateTerrainRegion(clean, {0, 0, 0}) == Status::Generated);
    assert(deactivateTerrainRegion(clean, {0, 0, 0}) == Status::Deactivated);
    failEveryAllocation(clean, {0, 0, 0}, discardUnchangedTerrainRegion, Status::DiscardedUnchanged);
}
} // namespace

int main() {
    verifyLifecycleAndCells();
    verifyBorders();
    verifyBudgets();
    verifyFullEditedCache();
    verifyPendingBoundary();
    verifyInvalidInput();
    verifyAllocationFailures();
    std::cout << "Terrain region tests passed; bounded activation/cache, edit restoration, safe discard, seam "
                 "updates and allocation rollback\n";
}
