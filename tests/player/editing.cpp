// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/BlockEditing.hpp"
#include "world/World.hpp"
#include <cassert>
#include <iostream>
#include <limits>
namespace voxel_tests::editing {
#ifdef NDEBUG
#error "Editing tests require active assertions"
#endif

namespace {

void makeCellKnown(World& world, GridPosition cell) {
    const auto address = splitChunkPosition(splitBlockPosition(cell).chunk);
    assert(ensureRegion(world, address.region));
}

void put(World& world, GridPosition position, BlockType type) {
    makeCellKnown(world, position);
    assert(setBlock(world, position.x, position.y, position.z, type));
}

void successfulEdits() {
    World world;
    put(world, {1, 1, 1}, BlockType::Dirt);
    world.changes.chunks.clear();
    const RayVector origin{1, 1, 5}, direction{0, 0, -1};
    auto edit = applyBlockEdit(world, EditAction::Place, origin, direction);
    assert(edit.status == EditStatus::Applied && samePosition(edit.position, {1, 1, 2}));
    assert(edit.before == BlockType::Air && edit.after == BlockType::Grass);
    assert(getBlock(world, 1, 1, 2) == BlockType::Grass && countBlocks(world) == 2);
    assert(world.changes.chunks.size() == 1 && world.changes.chunks.contains(ChunkKey{0, 0, 0}));
    assert(formatEditResult(edit) == "Edit place: applied at 1,1,2 (Air -> Grass)");
    world.changes.chunks.clear();
    edit = applyBlockEdit(world, EditAction::Break, origin, direction);
    assert(edit.status == EditStatus::Applied && samePosition(edit.position, {1, 1, 2}));
    assert(edit.before == BlockType::Grass && edit.after == BlockType::Air);
    assert(countBlocks(world) == 1 && getBlock(world, 1, 1, 2) == BlockType::Air);
    world.changes.chunks.clear();
    edit = applyBlockEdit(world, EditAction::Place, origin, direction, BlockType::Dirt);
    assert(edit.status == EditStatus::Applied && getBlock(world, 1, 1, 2) == BlockType::Dirt);

    // Requery after an independent edit: the old front hit is no longer authoritative
    const auto stale = castBlockRay(world, origin, direction, BlockSelectionReach);
    assert(samePosition(stale.block, {1, 1, 2}));
    assert(setBlock(world, 1, 1, 2, BlockType::Air));
    edit = applyBlockEdit(world, EditAction::Break, origin, direction);
    assert(edit.status == EditStatus::Applied && samePosition(edit.position, {1, 1, 1}));
    assert(countBlocks(world) == 0);
}

void rejectedEdits() {
    World world;
    put(world, {1, 1, 1}, BlockType::Grass);
    const auto regions = countRegions(world);
    const auto pending = world.changes.chunks; // Rejections preserve existing pending work too
    const RayVector origin{1, 1, 5}, direction{0, 0, -1};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    auto reject = [&](EditStatus expected, EditAction action, RayVector from, RayVector toward,
                      BlockType material = BlockType::Grass, double reach = 6, std::size_t budget = 128) {
        const auto result = applyBlockEdit(world, action, from, toward, material, reach, budget);
        assert(result.status == expected);
        assert(countBlocks(world) == 1 && countRegions(world) == regions);
        assert(getBlock(world, 1, 1, 1) == BlockType::Grass);
        assert(world.changes.chunks == pending);
    };
    reject(EditStatus::NoAction, EditAction::None, {nan, 0, 0}, direction);
    reject(EditStatus::InvalidAction, static_cast<EditAction>(90), origin, direction);
    reject(EditStatus::InvalidMaterial, EditAction::Place, origin, direction, BlockType::Air);
    reject(EditStatus::InvalidMaterial, EditAction::Place, origin, direction, static_cast<BlockType>(90));
    reject(EditStatus::InvalidRay, EditAction::Break, origin, {0, 0, 0});
    reject(EditStatus::InvalidRay, EditAction::Break, {nan, 1, 5}, direction);
    reject(EditStatus::InvalidRay, EditAction::Break, origin, {0, inf, 0});
    reject(EditStatus::InvalidRay, EditAction::Break, origin, direction, BlockType::Grass, -1);
    reject(EditStatus::InvalidRay, EditAction::Break, origin, direction, BlockType::Grass, inf);
    reject(EditStatus::TraversalLimit, EditAction::Break, origin, direction, BlockType::Grass, 6, 1);
    reject(EditStatus::NoTarget, EditAction::Break, {1, 1, 8}, direction);
    reject(EditStatus::NoTarget, EditAction::Place, {4, 4, 4}, {1, 0, 0});
    reject(EditStatus::RegionMissing, EditAction::Break, {-4, 1, 1}, {1, 0, 0});
    reject(EditStatus::InitialCellSolid, EditAction::Break, {1, 1, 1}, direction);
    reject(EditStatus::InitialCellSolid, EditAction::Place, {1, 1, 1}, direction);
    reject(EditStatus::CameraOverlap, EditAction::Place, {1, 1, 2.2}, direction);
    reject(EditStatus::CameraOverlap, EditAction::Place, {1, 1, 2.5}, direction);
    reject(EditStatus::CoordinateOutOfRange, EditAction::Break,
           {static_cast<double>(std::numeric_limits<int>::max()) + 2, 1, 1}, direction);

    // The reach endpoint is inclusive: the entry face is exactly six units away
    const auto endpoint = applyBlockEdit(world, EditAction::Break, {1, 1, 7.5}, direction);
    assert(endpoint.status == EditStatus::Applied && endpoint.selection.distance == 6);
}

void cornerCandidates() {
    {
        World world;
        put(world, {1, 1, 1}, BlockType::Grass);
        put(world, {0, 1, 1}, BlockType::Dirt);
        world.changes.chunks.clear();
        // A tied diagonal skips a side cell; the X-priority entry normal points into that cell
        const auto edit = applyBlockEdit(world, EditAction::Place, {0, 0, 1}, {1, 1, 0});
        assert(edit.selection.status == RaycastStatus::Hit);
        assert(edit.status == EditStatus::Occupied && samePosition(edit.position, {0, 1, 1}));
        assert(countBlocks(world) == 2 && world.changes.chunks.empty());
    }
    {
        World world;
        makeCellKnown(world, {-1, -1, 1});
        put(world, {0, 0, 1}, BlockType::Grass);
        world.changes.chunks.clear();
        const auto count = countRegions(world);
        const auto edit = applyBlockEdit(world, EditAction::Place, {-1, -1, 1}, {1, 1, 0});
        assert(edit.selection.status == RaycastStatus::Hit);
        assert(edit.status == EditStatus::RegionMissing && samePosition(edit.position, {-1, 0, 1}));
        assert(countRegions(world) == count && countBlocks(world) == 1 && world.changes.chunks.empty());
        assert(queryBlock(world, -1, 0, 1).status == BlockQueryStatus::RegionMissing);
    }
}

void checkedNeighbors() {
    const int low = std::numeric_limits<int>::min(), high = std::numeric_limits<int>::max();
    const GridPosition normals[] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
    for (const auto normal : normals) {
        GridPosition result{9, 8, 7};
        assert(adjacentBlockPosition({0, 0, 0}, normal, result) && samePosition(result, normal));
        const GridPosition edge{normal.x < 0 ? low : (normal.x > 0 ? high : 0),
                                normal.y < 0 ? low : (normal.y > 0 ? high : 0),
                                normal.z < 0 ? low : (normal.z > 0 ? high : 0)};
        result = {9, 8, 7};
        assert(!adjacentBlockPosition(edge, normal, result) && samePosition(result, {9, 8, 7}));
    }
    for (auto invalid : {GridPosition{0, 0, 0}, GridPosition{1, 1, 0}, GridPosition{low, 0, 0}}) {
        GridPosition result{9, 8, 7};
        assert(!adjacentBlockPosition({0, 0, 0}, invalid, result) && samePosition(result, {9, 8, 7}));
    }
}

void chunkAndRegionBorders() {
    // Cover both signs and all axes at chunk boundaries and region boundaries
    for (int axis = 0; axis < 3; ++axis) {
        for (int boundary : {-32, -16, 0, 16, 32}) {
            for (int sign : {-1, 1}) {
                int p[3] = {1, 1, 1};
                p[axis] = boundary + (sign > 0 ? -1 : 0);
                GridPosition target{p[0], p[1], p[2]};
                RayVector origin{static_cast<double>(p[0]), static_cast<double>(p[1]), static_cast<double>(p[2])};
                RayVector direction{0, 0, 0};
                origin[axis] += sign * 3;
                direction[axis] = -sign;
                p[axis] += sign;
                const GridPosition candidate{p[0], p[1], p[2]};
                World world;
                put(world, target, BlockType::Grass);
                makeCellKnown(world, candidate);
                p[axis] += sign * 2;
                makeCellKnown(world, {p[0], p[1], p[2]});
                world.changes.chunks.clear();
                const auto regions = countRegions(world);
                WorldChanges expected;
                markBlockChanged(expected, candidate);
                auto edit = applyBlockEdit(world, EditAction::Place, origin, direction, BlockType::Dirt);
                assert(edit.status == EditStatus::Applied && samePosition(edit.position, candidate));
                assert(world.changes.chunks == expected.chunks && expected.chunks.size() == 2);
                assert(countRegions(world) == regions && countBlocks(world) == 2);
                world.changes.chunks.clear();
                edit = applyBlockEdit(world, EditAction::Break, origin, direction);
                assert(edit.status == EditStatus::Applied && samePosition(edit.position, candidate));
                assert(getBlock(world, target.x, target.y, target.z) == BlockType::Grass);
                assert(countBlocks(world) == 1 && countRegions(world) == regions);
                assert(world.changes.chunks == expected.chunks);
            }
        }
    }
}

} // namespace

int run() {
    successfulEdits();
    rejectedEdits();
    cornerCandidates();
    checkedNeighbors();
    chunkAndRegionBorders();
    std::cout << "Editing data tests passed" << '\n';
return 0;
}
const bool registered=test_harness::add("editing",run);
}
