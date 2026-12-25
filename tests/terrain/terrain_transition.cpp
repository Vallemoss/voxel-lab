// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainStream.hpp"
#include "player/PlayerPhysics.hpp"
#include <cassert>
#include <iostream>
namespace voxel_tests::terrain_transition {
#ifdef NDEBUG
#error "Transition tests require active assertions"
#endif

namespace {
using Status = StreamStatus;
constexpr TerrainSettings flat{1337, 0, 0};

void start(TerrainStream& stream, PlayerBody& player) {
    assert(resetTerrainStream(stream, player) == Status::Updated);
    stream.regions.active.changes.chunks.clear();
}

void verifyStaging() {
    TerrainStream stream(flat);
    PlayerBody player;
    start(stream, player);
    auto& live = stream.regions.active;
    assert(setBlock(live, -1, 1, 3, BlockType::Dirt));
    live.changes.chunks.clear();
    player.feet[0] = 18;
    GridPosition destination;
    assert(terrainDestination(stream, player, destination) == Status::Preparing);
    TerrainTransition job(stream, destination);
    const auto* original = findRegion(live, {-1, 0, 0});
    int steps = 0;
    for (;;) {
        const auto oldCount = job.next.active.regions.size();
        const auto status = prepareTerrainStep(stream, job);
        assert(++steps < 20);
        if (steps > 1) {
            assert(job.next.active.regions.size() <= oldCount + 1);
        }
        assert(stream.center.x == 0 && stream.regions.inactive.empty());
        assert(findRegion(live, {-1, 0, 0}) == original && live.changes.chunks.empty());
        assert(queryBlock(live, -1, 1, 3).type == BlockType::Dirt);
        assert(queryBlock(live, 32, 0, 0).status == BlockQueryStatus::RegionMissing);
        if (status == Status::Ready) {
            break;
        }
        assert(status == Status::Preparing);
    }
    assert(steps == 6); // Snapshot, four incoming regions and final cache merge.
    assert(job.next.active.regions.size() == 8 && job.next.inactive.size() == 4);
    assert(terrainBodyFits(job.next.active, player));
    assert(queryBlock(job.next.active, 32, 0, 0).type == BlockType::Grass);
    assert(job.next.active.changes.chunks.contains({-1, 0, 0}));
    assert(job.next.active.changes.chunks.contains({0, 0, 0}));
    publishTerrain(stream, job);
    assert(stream.center.x == 1 && live.regions.size() == 8);
    assert(queryBlock(live, -1, 1, 3).status == BlockQueryStatus::RegionMissing);
    assert(resetTerrainStream(stream, player) == Status::Updated);
    assert(queryBlock(live, -1, 1, 3).type == BlockType::Dirt);
}

void verifyDiagonalAndCancellation() {
    TerrainStream stream(flat);
    PlayerBody player;
    start(stream, player);
    auto& live = stream.regions.active;
    player.feet = {-19, 0.5, 18};
    GridPosition target;
    assert(terrainDestination(stream, player, target) == Status::Preparing);
    assert(samePosition(target, {-1, 0, 1}));
    {
        TerrainTransition job(stream, target);
        for (int i = 0; i < 3; ++i) {
            assert(prepareTerrainStep(stream, job) == Status::Preparing);
        }
        player.feet[0] = 0;
        assert(terrainDestination(stream, player, target) == Status::Preparing);
        assert(!samePosition(target, job.target));
    }
    assert(live.changes.chunks.empty() && stream.regions.inactive.empty());
    assert(setBlock(live, 0, 1, -1, BlockType::Dirt));
    live.changes.chunks.clear();
    TerrainTransition fresh(stream, target);
    while (prepareTerrainStep(stream, fresh) == Status::Preparing) {
    }
    assert(fresh.phase == TerrainTransition::Phase::Complete);
    assert(getRegionBlock(fresh.next.inactive.at({0, 0, -1}), 0, 1, -1) == BlockType::Dirt);
    player.feet = {0, 0.5, -2};
    assert(!terrainBodyFits(fresh.next.active, player));
    assert(terrainDestination(stream, player, target) == Status::Stable);
    assert(queryBlock(live, 0, 1, -1).type == BlockType::Dirt);
}

void verifyContinuousMotion() {
    TerrainStream stream(flat);
    PlayerBody player;
    start(stream, player);
    World& world = stream.regions.active;
    PlayerPhysicsState physics;
    std::optional<TerrainTransition> job;
    int shifts = 0;
    int wait = 0;
    for (int frame = 0; frame < 1800; ++frame) {
        const auto tick =
            advancePlayerPhysics(world, player, physics, {3.0 /* fixed legacy capture speed */, 0, 0}, false, 1.0 / 30);
        assert(tick.status == PlayerPhysicsStatus::Completed && physics.grounded && !tick.motion.blocked[0]);
        GridPosition target;
        const auto status = terrainDestination(stream, player, target);
        if (status == Status::Stable) {
            continue;
        }
        assert(status == Status::Preparing);
        if (!job) {
            job.emplace(stream, target);
        }
        const auto previous = job->next.inactive.size() + job->outgoing.size();
        const auto stage = prepareTerrainStep(stream, *job);
        assert(stage == Status::Preparing || stage == Status::Ready);
        assert(previous <= 1 + job->next.inactive.size() + job->outgoing.size());
        if (stage == Status::Preparing || ++wait < 32) {
            continue; // Simulate pending GPU preparation.
        }
        assert(terrainBodyFits(job->next.active, player));
        publishTerrain(stream, *job);
        job.reset();
        world.changes.chunks.clear();
        invalidatePlayerHistory(physics);
        ++shifts;
        wait = 0;
    }
    assert(shifts == 5 && stream.center.x == 5 && stream.regions.inactive.size() == 8);
}
} // namespace

int run() {
    verifyStaging();
    verifyDiagonalAndCancellation();
    verifyContinuousMotion();
    std::cout << "Terrain transition tests passed: staged ownership, cancellation and moving body\n";
return 0;
}
const bool registered=test_harness::add("terrain_transition",run);
}
