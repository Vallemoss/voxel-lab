// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainStream.hpp"
#include "render/geometry/Mesh.hpp"
#include "player/PlayerPhysics.hpp"
#include "player/PlayerView.hpp"
#include "player/Raycast.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
namespace voxel_tests::terrain_stream {
#ifdef NDEBUG
#error "Terrain stream tests require active assertions"
#endif

namespace {
using Status = StreamStatus;
constexpr TerrainSettings flat{1337, 0, 0};

// Simulate a successful mesh consumer. Actual GPU uploads are checked separately.
void acknowledge(World& world) {
    assert(world.changes.chunks.size() <= TerrainRegionPendingChunkLimit);
    world.changes.chunks.clear();
}

void checkWindow(const TerrainStream& stream, int x, int z) {
    const auto& set = stream.regions;
    assert(samePosition(stream.center, {x, 0, z}));
    assert(set.active.regions.size() == 8 && set.inactive.size() <= TerrainInactiveRegionLimit);
    for (int rz = z - 1; rz <= z; ++rz) {
        for (int rx = x - 1; rx <= x; ++rx) {
            for (int y = 0; y <= 1; ++y) {
                assert(findRegion(set.active, {rx, y, rz}));
                assert(!set.inactive.contains({rx, y, rz}));
            }
        }
    }
    assert(queryBlock(set.active, (x + 1) * 32, 0, z * 32).status == BlockQueryStatus::RegionMissing);
    assert(queryBlock(set.active, x * 32, 0, (z - 1) * 32 - 1).status == BlockQueryStatus::RegionMissing);
}

void verifyStartupAndSeams() {
    TerrainStream stream;
    PlayerBody player;
    World& world = stream.regions.active;
    assert(resetTerrainStream(stream, player) == Status::Updated);
    checkWindow(stream, 0, 0);
    assert(player.feet == CollisionVector({0, 16.5, 0}));
    std::size_t blocks = 0;
    for (int z = -32; z < 32; ++z) {
        for (int x = -32; x < 32; ++x) {
            int height;
            assert(sampleTerrainHeight(stream.regions.settings, x, z, height));
            blocks += height + 1;
            assert(queryBlock(world, x, height, z).type == BlockType::Grass);
        }
    }
    assert(countBlocks(world) == blocks);
    acknowledge(world);
    assert(followTerrainPlayer(stream, player) == Status::Stable && world.changes.chunks.empty());
    assert(setBlock(world, -1, 0, 0, BlockType::Air));
    player.feet = {17.49, 25, 0};
    assert(followTerrainPlayer(stream, player) == Status::Stable);
    player.feet[0] = 17.5;
    assert(followTerrainPlayer(stream, player) == Status::Updated);
    checkWindow(stream, 1, 0);
    assert(world.changes.chunks.contains({-2, 0, 0}) && world.changes.chunks.contains({-1, 0, 0}));
    assert(world.changes.chunks.contains({0, 0, 0}) && world.changes.chunks.contains({1, 0, 0}));
    assert(world.changes.chunks.contains({2, 0, 0}));
    assert(buildChunkMesh(world, {-1, 0, 0}).status == SurfaceStatus::RegionMissing);
    assert(queryBlock(world, -1, 0, 0).status == BlockQueryStatus::RegionMissing);
    acknowledge(world);
    player.feet[0] = 13.51;
    assert(followTerrainPlayer(stream, player) == Status::Stable);
    player.feet[0] = 13.5;
    assert(followTerrainPlayer(stream, player) == Status::Updated);
    checkWindow(stream, 0, 0);
    assert(queryBlock(world, -1, 0, 0).type == BlockType::Air);
    acknowledge(world);
    player.feet = {-18.5, 25, -18.5};
    assert(followTerrainPlayer(stream, player) == Status::Updated);
    checkWindow(stream, -1, -1);
    assert(queryBlock(world, -64, 0, -64).type == BlockType::Dirt);
    assert(resetTerrainStream(stream, player) == Status::Updated);
    checkWindow(stream, 0, 0);
    std::cout << "Streaming terrain: " << blocks << " initial blocks\n";
}

void verifyWalking() {
    TerrainStream stream(flat);
    PlayerBody player;
    PlayerPhysicsState physics;
    auto& world = stream.regions.active;
    assert(resetTerrainStream(stream, player) == Status::Updated);
    acknowledge(world);
    assert(setBlock(world, 0, 0, 3, BlockType::Air));
    assert(setBlock(world, -1, 1, 3, BlockType::Dirt));
    acknowledge(world);
    int shifts = 0;
    for (int direction : {1, -1}) {
        for (int frame = 0; frame < 480; ++frame) {
            const auto tick =
                advancePlayerPhysics(world, player, physics, {direction * 3.0 /* fixed legacy capture speed */, 0, 0}, false, 0.1);
            assert(tick.status == PlayerPhysicsStatus::Completed && physics.grounded &&
                   !tick.motion.blocked[0]);
            const auto result = followTerrainPlayer(stream, player);
            assert(result == Status::Stable || result == Status::Updated);
            if (result == Status::Updated) {
                ++shifts;
                invalidatePlayerHistory(physics);
                checkWindow(stream, stream.center.x, 0);
                assert(!world.changes.chunks.empty());
                acknowledge(world);
            }
            const auto view = samplePlayerView(world, player, physics, true);
            assert(view.status == PlayerViewStatus::Ready);
            const auto hit = castBlockRay(world, view.eye, {0, -1, 0}, 6.0);
            assert(hit.status == RaycastStatus::Hit);
        }
        if (direction == 1) {
            assert(std::abs(player.feet[0] - 144) < 1e-6);
            assert(queryBlock(world, 0, 0, 3).status == BlockQueryStatus::RegionMissing);
        }
    }
    assert(shifts == 8 && std::abs(player.feet[0]) < 1e-6);
    checkWindow(stream, 0, 0);
    assert(queryBlock(world, 0, 0, 3).type == BlockType::Air);
    assert(queryBlock(world, -1, 1, 3).type == BlockType::Dirt);
}

void verifyReset() {
    TerrainStream stream(flat);
    PlayerBody player;
    auto& world = stream.regions.active;
    assert(resetTerrainStream(stream, player) == Status::Updated);
    assert(setBlock(world, 0, 1, 0, BlockType::Dirt));
    for (double x : {18.0, 50.0, 82.0, 114.0}) {
        player.feet[0] = x;
        assert(followTerrainPlayer(stream, player) == Status::Updated);
        acknowledge(world);
    }
    assert(resetTerrainStream(stream, player) == Status::Updated);
    assert(player.feet == CollisionVector({0, 1.5, 0}));
    checkWindow(stream, 0, 0);

    // Deny every origin column by blocking headroom at the top of known space.
    for (int z = -16; z < 16; ++z) {
        for (int x = -16; x < 16; ++x) {
            assert(setBlock(world, x, 63, z, BlockType::Dirt));
        }
    }
    player.feet = {18, 0.5, 0};
    assert(followTerrainPlayer(stream, player) == Status::Updated);
    acknowledge(world);
    const auto before = player.feet;
    assert(resetTerrainStream(stream, player) == Status::NoSpawn);
    assert(before == player.feet && world.changes.chunks.empty());
    checkWindow(stream, 1, 0);
    assert(setBlock(world, 0, 63, 0, BlockType::Air));
    assert(resetTerrainStream(stream, player) == Status::Updated);
    assert(player.feet == CollisionVector({0, 1.5, 0}));
}

void verifyEditedCache() {
    TerrainStream stream(flat);
    PlayerBody player;
    auto& world = stream.regions.active;
    assert(resetTerrainStream(stream, player) == Status::Updated);
    for (int i = 0; i < 3; ++i) {
        for (int y : {1, 32}) {
            for (int z : {-1, 1}) {
                assert(setBlock(world, (i - 1) * 32, y, z, BlockType::Dirt));
            }
        }
        acknowledge(world);
        player.feet[0] = 18 + i * 32;
        const auto result = followTerrainPlayer(stream, player);
        if (i < 2) {
            assert(result == Status::Updated);
        } else {
            assert(result == Status::CacheFull);
        }
    }
    checkWindow(stream, 2, 0);
    assert(stream.regions.inactive.size() == 8 && world.changes.chunks.empty());
    assert(followTerrainPlayer(stream, player) == Status::CacheFull);
    assert(queryBlock(world, 32, 32, 1).type == BlockType::Dirt);
    const auto stopped = movePlayer(world, player, {15, 0, 0});
    assert(stopped.blocked[0] && stopped.lastCollision.status == CollisionStatus::RegionMissing);
    assert(player.feet[0] < 95.5);
    // A full cache may still exchange edited regions when the destination is already cached.
    assert(resetTerrainStream(stream, player) == Status::Updated);
    checkWindow(stream, 0, 0);
    assert(queryBlock(world, -32, 32, 1).type == BlockType::Dirt);
    assert(queryBlock(world, 0, 1, -1).type == BlockType::Dirt);
    assert(getRegionBlock(stream.regions.inactive.at({1, 1, 0}), 32, 32, 1) == BlockType::Dirt);
}

void verifyRefusals() {
    PlayerBody player;
    TerrainStream invalid({1337, -1, 20});
    assert(resetTerrainStream(invalid, player) == Status::InvalidTerrain);
    assert(invalid.regions.active.regions.empty());
    TerrainStream stream(flat);
    auto& world = stream.regions.active;
    assert(resetTerrainStream(stream, player) == Status::Updated);
    acknowledge(world);
    player.feet[0] = std::numeric_limits<double>::quiet_NaN();
    assert(followTerrainPlayer(stream, player) == Status::UnsafePlayer);
    player.feet = {40, 0.5, 0};
    assert(followTerrainPlayer(stream, player) == Status::UnsafePlayer);
    player.feet = {18, 0.5, 0};
    for (int i = 0; i < 512; ++i) {
        world.changes.chunks.insert({1000 + i, 0, 0});
    }
    const auto keys = world.changes.chunks;
    assert(followTerrainPlayer(stream, player) == Status::PendingWorkLimit);
    checkWindow(stream, 0, 0);
    assert(stream.regions.inactive.empty() && keys == world.changes.chunks);
    acknowledge(world);
    assert(followTerrainPlayer(stream, player) == Status::Updated);
}
} // namespace

int run() {
    verifyStartupAndSeams();
    verifyWalking();
    verifyReset();
    verifyEditedCache();
    verifyRefusals();
    std::cout << "Terrain stream tests passed: traversal, seams, cache pressure and safe reset\n";
return 0;
}
const bool registered=test_harness::add("terrain_stream",run);
}
