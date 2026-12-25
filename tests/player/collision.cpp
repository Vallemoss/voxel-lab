// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/Collision.hpp"
#include "player/PlayerBody.hpp"
#include "render/SceneSpace.hpp"
#include "world/World.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <vector>
namespace voxel_tests::collision {
#ifdef NDEBUG
#error "Collision tests require active assertions"
#endif

namespace {

void makeKnown(World& world, GridPosition cell) {
    assert(ensureRegion(world, splitChunkPosition(splitBlockPosition(cell).chunk).region));
}
void put(World& world, GridPosition cell, BlockType type) {
    makeKnown(world, cell);
    assert(setBlock(world, cell.x, cell.y, cell.z, type));
}
Aabb blockBox(GridPosition cell) {
    return {{cell.x - 0.5, cell.y - 0.5, cell.z - 0.5},
            {cell.x + 0.5, cell.y + 0.5, cell.z + 0.5}};
}
bool near(double first, double second) { return std::abs(first - second) < 1e-12; }

void boxGeometry() {
    const Aabb unit = blockBox({0, 0, 0});
    assert(validAabb(unit) && relateBoxes(unit, unit) == BoxRelation::Overlapping);
    for (int x = -1; x <= 1; ++x) for (int y = -1; y <= 1; ++y) for (int z = -1; z <= 1; ++z) {
        if (x == 0 && y == 0 && z == 0) continue;
        const Aabb touching = blockBox({x, y, z});
        assert(relateBoxes(unit, touching) == BoxRelation::Separated);
        assert(relateBoxes(touching, unit) == BoxRelation::Separated);
        Aabb penetrating = touching;
        const double offset[3] = {x * 1e-6, y * 1e-6, z * 1e-6};
        for (int axis = 0; axis < 3; ++axis) {
            penetrating.min[axis] -= offset[axis];penetrating.max[axis] -= offset[axis];
        }
        assert(relateBoxes(unit, penetrating) == BoxRelation::Overlapping);
    }
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Aabb invalid[] = {{{0, 0, 0}, {0, 1, 1}}, {{1, 0, 0}, {0, 1, 1}},
        {{nan, 0, 0}, {1, 1, 1}}, {{0, 0, 0}, {1, std::numeric_limits<double>::infinity(), 1}}};
    World world;
    for (const Aabb& box : invalid) {
        assert(!validAabb(box) && relateBoxes(unit, box) == BoxRelation::InvalidBox);
        const auto result = queryWorldBox(world, box);
        assert(result.status == CollisionStatus::InvalidBox && result.queriedCells == 0);
    }
}

void playerGeometry() {
    PlayerBody player;
    player.feet = {1, 0.5, 1};
    Aabb bounds;
    assert(playerBounds(player, bounds));
    assert(near(bounds.min[0], 0.7) && near(bounds.max[0], 1.3));
    assert(near(bounds.min[1], 0.5) && near(bounds.max[1], 2.3));
    assert(near(bounds.min[2], 0.7) && near(bounds.max[2], 1.3));
    CollisionVector eye;
    assert(playerEyePosition(player, eye) && near(eye[1], 2.12));

    const auto globalEye = renderToWorldPoint({6, 5, 8});
    assert(globalEye == CollisionVector({6, 13, 8}));
    assert(setPlayerEyePosition(player, globalEye));
    assert(near(player.feet[1], 11.38));
    assert(playerEyePosition(player, eye));
    const auto rendered = worldToRenderPoint(eye);
    assert(near(rendered[0], 6) && near(rendered[1], 5) && near(rendered[2], 8));

    const Aabb sentinel{{7, 8, 9}, {10, 11, 12}};
    for (int field = 0; field < 6; ++field) {
        PlayerBody invalid;
        if (field == 0) invalid.width = 0;
        if (field == 1) invalid.height = -1;
        if (field == 2) invalid.eyeHeight = invalid.height;
        if (field == 3) invalid.feet[0] = std::numeric_limits<double>::quiet_NaN();
        if (field == 4) invalid.width = std::numeric_limits<double>::infinity();
        if (field == 5) invalid.feet[0] = 1e30; // Width collapses at this scale
        Aabb unchanged = sentinel;
        assert(!playerBounds(invalid, unchanged));
        assert(unchanged.min == sentinel.min && unchanged.max == sentinel.max);
    }
    const auto previous = player.feet;
    assert(!setPlayerEyePosition(player, {0, std::numeric_limits<double>::infinity(), 0}));
    assert(player.feet == previous);
    PlayerBody large;
    large.feet[1] = 1e16;
    assert(playerBounds(large, bounds));
    CollisionVector untouched{7, 8, 9};
    assert(!playerEyePosition(large, untouched) && untouched == CollisionVector({7, 8, 9}));

    World world;
    put(world, {1, 0, 1}, BlockType::Grass);
    player = PlayerBody{};player.feet = {1, 0.5, 1};
    assert(playerBounds(player, bounds));
    assert(queryWorldBox(world, bounds).status == CollisionStatus::Clear); // Standing contact
    player.feet[1] = std::nextafter(0.5, 0.0);
    assert(playerBounds(player, bounds));
    assert(queryWorldBox(world, bounds).status == CollisionStatus::Solid);

    player.feet = {1.3, 0.5, 1};
    put(world, {2, 1, 1}, BlockType::Dirt);
    assert(playerBounds(player, bounds) && playerEyePosition(player, eye));
    const auto result = queryWorldBox(world, bounds);
    assert(result.status == CollisionStatus::Solid && samePosition(result.block, {2, 1, 1}));
    assert(getBlock(world, 1, 2, 1) == BlockType::Air); // Eye cell empty, shoulder still blocked
}

void halfCellBoundaries() {
    for (int sign : {-1, 1}) {
        const GridPosition target{sign, sign, sign};
        const CollisionVector center{static_cast<double>(sign), static_cast<double>(sign), static_cast<double>(sign)};
        World world;put(world, target, BlockType::Grass);
        for (int axis = 0; axis < 3; ++axis) {
            for (int side : {-1, 1}) {
                int p[3] = {sign, sign, sign};p[axis] += side;
                makeKnown(world, {p[0], p[1], p[2]});
                Aabb probe;
                for (int dim = 0; dim < 3; ++dim) {
                    probe.min[dim] = center[dim] - 0.25;probe.max[dim] = center[dim] + 0.25;
                }
                if (side > 0) {probe.min[axis] = center[axis] + 0.5;probe.max[axis] = center[axis] + 1.0;}
                else {probe.min[axis] = center[axis] - 1.0;probe.max[axis] = center[axis] - 0.5;}
                auto result = queryWorldBox(world, probe);
                assert(result.status == CollisionStatus::Clear && result.queriedCells == 1);
                if (side > 0) probe.min[axis] = std::nextafter(probe.min[axis], -std::numeric_limits<double>::infinity());
                else probe.max[axis] = std::nextafter(probe.max[axis], std::numeric_limits<double>::infinity());
                result = queryWorldBox(world, probe);
                assert(result.status == CollisionStatus::Solid && samePosition(result.block, target));
            }
        }
    }
    // The smallest positive represented overlap near a half-cell must not be rounded away
    World world;put(world, {0, 1, 1}, BlockType::Dirt);
    const Aabb thin{{std::nextafter(0.5, 0.0), 0.75, 0.75}, {0.5, 1.25, 1.25}};
    assert(queryWorldBox(world, thin).status == CollisionStatus::Solid);
}

void missingDataAndPurity() {
    World world;
    const Aabb crossing{{-0.6, 0.75, 0.75}, {0.4, 1.25, 1.25}};
    auto result = queryWorldBox(world, crossing);
    assert(result.status == CollisionStatus::RegionMissing && result.queriedCells == 2 && countRegions(world) == 0);
    put(world, {0, 1, 1}, BlockType::Dirt);
    const auto pending = world.changes.chunks;
    result = queryWorldBox(world, crossing);
    assert(result.status == CollisionStatus::Solid && samePosition(result.block, {0, 1, 1}));
    assert(result.type == BlockType::Dirt && result.queriedCells == 2);
    assert(world.changes.chunks == pending && countRegions(world) == 1 && countBlocks(world) == 1);
    assert(setBlock(world, 0, 1, 1, BlockType::Air));
    result = queryWorldBox(world, crossing);
    assert(result.status == CollisionStatus::RegionMissing && samePosition(result.block, {-1, 1, 1}));
    makeKnown(world, {-1, 1, 1});
    const auto existing = world.changes.chunks;
    result = queryWorldBox(world, crossing);
    assert(result.status == CollisionStatus::Clear && result.queriedCells == 2);
    assert(world.changes.chunks == existing && countRegions(world) == 2 && countBlocks(world) == 0);
}

void budgetsAndDomain() {
    World world;makeKnown(world, {0, 0, 0});
    const Aabb eight{{-0.5, -0.5, -0.5}, {1.5, 1.5, 1.5}};
    auto result = queryWorldBox(world, eight, 7);
    assert(result.status == CollisionStatus::CellLimit && result.queriedCells == 0);
    result = queryWorldBox(world, eight, 8);
    assert(result.status == CollisionStatus::Clear && result.queriedCells == 8);
    const Aabb fullChunk{{-0.5, -0.5, -0.5}, {15.5, 15.5, 15.5}};
    result = queryWorldBox(world, fullChunk, CollisionHardCellLimit);
    assert(result.status == CollisionStatus::Clear && result.queriedCells == CollisionHardCellLimit);
    for (std::size_t budget : {std::size_t{0}, CollisionHardCellLimit + 1}) {
        result = queryWorldBox(world, eight, budget);
        assert(result.status == CollisionStatus::InvalidBudget && result.queriedCells == 0);
    }
    const double low = std::numeric_limits<int>::min(), high = std::numeric_limits<int>::max();
    const Aabb entireDomain{{low - 0.5, low - 0.5, low - 0.5}, {high + 0.5, high + 0.5, high + 0.5}};
    result = queryWorldBox(world, entireDomain, CollisionHardCellLimit);
    assert(result.status == CollisionStatus::CellLimit && result.queriedCells == 0);
    for (int axis = 0; axis < 3; ++axis) for (bool upper : {false, true}) {
        int p[3] = {1, 1, 1};p[axis] = upper ? std::numeric_limits<int>::max() : std::numeric_limits<int>::min();
        const GridPosition cell{p[0], p[1], p[2]};
        World edge;put(edge, cell, BlockType::Grass);
        Aabb box = blockBox(cell);
        result = queryWorldBox(edge, box);
        assert(result.status == CollisionStatus::Solid && samePosition(result.block, cell));
        if (upper) box.max[axis] = std::nextafter(box.max[axis], std::numeric_limits<double>::infinity());
        else box.min[axis] = std::nextafter(box.min[axis], -std::numeric_limits<double>::infinity());
        result = queryWorldBox(edge, box);
        assert(result.status == CollisionStatus::CoordinateOutOfRange && result.queriedCells == 0);
    }
}

void chunkAndRegionBorders() {
    for (int axis = 0; axis < 3; ++axis) for (int boundary : {-32, -16, 0, 16, 32}) {
        int p[3] = {1, 1, 1};p[axis] = boundary;
        const GridPosition solid{p[0], p[1], p[2]};
        World world;put(world, solid, BlockType::Dirt);
        --p[axis];makeKnown(world, {p[0], p[1], p[2]});
        Aabb crossing = blockBox(solid);
        crossing.min[axis] -= 0.25;
        auto result = queryWorldBox(world, crossing);
        assert(result.status == CollisionStatus::Solid && samePosition(result.block, solid));
        assert(setBlock(world, solid.x, solid.y, solid.z, BlockType::Air));
        result = queryWorldBox(world, crossing);
        assert(result.status == CollisionStatus::Clear && result.queriedCells == 2);
    }
}

bool bruteOverlap(const Aabb& query, GridPosition cell) {
    const int center[3] = {cell.x, cell.y, cell.z};
    for (int axis = 0; axis < 3; ++axis) {
        const double intersectionMin = std::max(query.min[axis], center[axis] - 0.5);
        const double intersectionMax = std::min(query.max[axis], center[axis] + 0.5);
        if (!(intersectionMin < intersectionMax)) return false;
    }
    return true;
}
void independentOracle() {
    World world;
    for (int x : {-1, 0}) for (int y : {-1, 0}) for (int z : {-1, 0}) assert(ensureRegion(world, {x, y, z}));
    std::mt19937 random(322);
    std::uniform_int_distribution<int> coordinate(-10, 10);
    std::uniform_real_distribution<double> center(-12, 12), extent(0.01, 2.5);
    std::set<std::array<int, 3>> unique;
    std::vector<GridPosition> solids;
    while (solids.size() < 100) {
        const std::array<int, 3> p{coordinate(random), coordinate(random), coordinate(random)};
        if (!unique.insert(p).second) continue;
        const GridPosition cell{p[0], p[1], p[2]};solids.push_back(cell);
        assert(setBlock(world, cell.x, cell.y, cell.z, solids.size() % 2 ? BlockType::Grass : BlockType::Dirt));
    }
    const auto pending = world.changes.chunks;
    for (std::size_t sample = 0; sample < 500; ++sample) {
        Aabb box;
        const GridPosition chosen = solids[sample % solids.size()];
        const double selected[3] = {static_cast<double>(chosen.x), static_cast<double>(chosen.y), static_cast<double>(chosen.z)};
        for (int axis = 0; axis < 3; ++axis) {
            const double midpoint = sample % 2 ? selected[axis] : center(random);
            box.min[axis] = midpoint - extent(random);box.max[axis] = midpoint + extent(random);
        }
        bool expected = false;
        for (const auto cell : solids) if (bruteOverlap(box, cell)) expected = true;
        const auto result = queryWorldBox(world, box);
        assert(result.status == (expected ? CollisionStatus::Solid : CollisionStatus::Clear));
        assert(result.queriedCells > 0 && result.queriedCells <= CollisionDefaultCellLimit);
        if (expected) {
            assert(bruteOverlap(box, result.block));
            assert(getBlock(world, result.block.x, result.block.y, result.block.z) == result.type);
        }
    }
    assert(countBlocks(world) == 100 && countRegions(world) == 8 && world.changes.chunks == pending);
}

} // namespace

int run() {
    boxGeometry();playerGeometry();halfCellBoundaries();missingDataAndPurity();
    budgetsAndDomain();chunkAndRegionBorders();independentOracle();
    std::cout << "Collision data tests passed; player bounds, strict overlap, availability, budgets, borders and 500 oracle queries" << '\n';
return 0;
}
const bool registered=test_harness::add("collision",run);
}
