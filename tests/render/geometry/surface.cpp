// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/geometry/Surface.hpp"
#include "world/World.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <limits>
#include <set>
namespace voxel_tests::surface {
#ifdef NDEBUG
#error "Surface tests require active assertions"
#endif

namespace {

using FaceKey = std::array<int, 4>;

FaceKey keyOf(const ExposedFace& face) {
    return {face.block.x, face.block.y, face.block.z, static_cast<int>(face.direction)};
}

void place(World& world, const GridPosition& position, BlockType type) {
    const GridPosition region = splitChunkPosition(splitBlockPosition(position).chunk).region;
    assert(ensureRegion(world, region));
    assert(setBlock(world, position.x, position.y, position.z, type));
}

std::size_t countFace(const ChunkSurface& surface, const GridPosition& position, FaceDirection direction) {
    std::size_t count = 0;
    for (const ExposedFace& face : surface.faces) {
        if (samePosition(face.block, position) && face.direction == direction) ++count;
    }
    return count;
}

// Independent direction decoding validates descriptors, not just total counts
GridPosition offsetOf(FaceDirection direction) {
    switch (direction) {
        case FaceDirection::PositiveX: return {1, 0, 0};
        case FaceDirection::NegativeX: return {-1, 0, 0};
        case FaceDirection::PositiveY: return {0, 1, 0};
        case FaceDirection::NegativeY: return {0, -1, 0};
        case FaceDirection::PositiveZ: return {0, 0, 1};
        case FaceDirection::NegativeZ: return {0, 0, -1};
    }
    assert(false);
    return {};
}

void validate(const World& world, const GridPosition& chunk, const ChunkSurface& surface) {
    assert(surface.status == SurfaceStatus::Ready);
    std::set<FaceKey> keys;
    std::size_t missing = 0;
    std::size_t boundary = 0;
    for (const ExposedFace& face : surface.faces) {
        assert(keys.insert(keyOf(face)).second);
        assert(samePosition(splitBlockPosition(face.block).chunk, chunk));
        const BlockQuery owner = queryBlock(world, face.block.x, face.block.y, face.block.z);
        assert(owner.status == BlockQueryStatus::Available && owner.type == face.type);
        assert(face.type == BlockType::Grass || face.type == BlockType::Dirt);
        const GridPosition offset = offsetOf(face.direction);
        const long long x = static_cast<long long>(face.block.x) + offset.x;
        const long long y = static_cast<long long>(face.block.y) + offset.y;
        const long long z = static_cast<long long>(face.block.z) + offset.z;
        const long long low = std::numeric_limits<int>::min();
        const long long high = std::numeric_limits<int>::max();
        if (x < low || x > high || y < low || y > high || z < low || z > high) {
            ++boundary;
        } else {
            const BlockQuery neighbor = queryBlock(world, static_cast<int>(x), static_cast<int>(y), static_cast<int>(z));
            if (neighbor.status == BlockQueryStatus::RegionMissing) ++missing;
            else assert(neighbor.type == BlockType::Air);
        }
    }
    assert(missing == surface.missingNeighborFaces);
    assert(boundary == surface.coordinateBoundaryFaces);
}

void testMissingEmptyAndRange() {
    World world;
    const ChunkSurface absent = buildChunkSurface(world, {0, 0, 0});
    assert(absent.status == SurfaceStatus::RegionMissing && absent.faces.empty());
    assert(countRegions(world) == 0);
    assert(ensureRegion(world, {0, 0, 0}));
    const ChunkSurface empty = buildChunkSurface(world, {0, 0, 0});
    validate(world, {0, 0, 0}, empty);
    assert(empty.faces.empty() && empty.solidBlocks == 0);
    for (int value : {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
        const ChunkSurface outside = buildChunkSurface(world, {value, 0, 0});
        assert(outside.status == SurfaceStatus::CoordinateOutOfRange);
        assert(outside.faces.empty() && outside.solidBlocks == 0);
    }
    assert(countRegions(world) == 1 && countBlocks(world) == 0);
}

void testInsideChunk() {
    World world;
    const GridPosition first = {1, 1, 1};
    const GridPosition second = {2, 1, 1};
    place(world, first, BlockType::Grass);
    const ChunkSurface single = buildChunkSurface(world, {0, 0, 0});
    validate(world, {0, 0, 0}, single);
    assert(single.solidBlocks == 1 && single.faces.size() == 6);
    assert(single.missingNeighborFaces == 0);
    const std::array<FaceDirection, 6> directions = {FaceDirection::PositiveX, FaceDirection::NegativeX,
        FaceDirection::PositiveY, FaceDirection::NegativeY, FaceDirection::PositiveZ, FaceDirection::NegativeZ};
    for (FaceDirection direction : directions) assert(countFace(single, first, direction) == 1);

    place(world, second, BlockType::Dirt);
    const ChunkSurface pair = buildChunkSurface(world, {0, 0, 0});
    validate(world, {0, 0, 0}, pair);
    assert(pair.solidBlocks == 2 && pair.faces.size() == 10);
    assert(countFace(pair, first, FaceDirection::PositiveX) == 0);
    assert(countFace(pair, second, FaceDirection::NegativeX) == 0);
    assert(setBlock(world, second.x, second.y, second.z, BlockType::Air));
    place(world, {2, 2, 1}, BlockType::Dirt);
    const ChunkSurface diagonal = buildChunkSurface(world, {0, 0, 0});
    validate(world, {0, 0, 0}, diagonal);
    assert(diagonal.faces.size() == 12);
    assert(single.faces.size() == 6 && pair.faces.size() == 10);
}

void checkSeam(std::size_t axis, int lower) {
    World world;
    GridPosition first = {1, 1, 1};
    GridPosition second = first;
    if (axis == 0) { first.x = lower; second.x = lower + 1; }
    if (axis == 1) { first.y = lower; second.y = lower + 1; }
    if (axis == 2) { first.z = lower; second.z = lower + 1; }
    const GridPosition leftChunk = splitBlockPosition(first).chunk;
    const GridPosition rightChunk = splitBlockPosition(second).chunk;
    assert(!samePosition(leftChunk, rightChunk));
    place(world, first, BlockType::Grass);
    place(world, second, BlockType::Dirt);
    const ChunkSurface left = buildChunkSurface(world, leftChunk);
    const ChunkSurface right = buildChunkSurface(world, rightChunk);
    validate(world, leftChunk, left); validate(world, rightChunk, right);
    assert(left.solidBlocks == 1 && right.solidBlocks == 1);
    assert(left.faces.size() == 5 && right.faces.size() == 5);
    const std::array<FaceDirection, 3> positive = {FaceDirection::PositiveX, FaceDirection::PositiveY, FaceDirection::PositiveZ};
    const std::array<FaceDirection, 3> negative = {FaceDirection::NegativeX, FaceDirection::NegativeY, FaceDirection::NegativeZ};
    assert(countFace(left, first, positive[axis]) == 0);
    assert(countFace(right, second, negative[axis]) == 0);
    assert(setBlock(world, second.x, second.y, second.z, BlockType::Air));
    const ChunkSurface rebuilt = buildChunkSurface(world, leftChunk);
    validate(world, leftChunk, rebuilt);
    assert(rebuilt.faces.size() == 6);
    assert(buildChunkSurface(world, rightChunk).faces.empty());
    assert(left.faces.size() == 5);
}

void testSeams() {
    const std::array<int, 3> sizes = {RegionWidth, RegionHeight, RegionDepth};
    for (std::size_t axis = 0; axis < sizes.size(); ++axis) {
        checkSeam(axis, ChunkSize - 1);
        checkSeam(axis, sizes[axis] * ChunkSize - 1);
        checkSeam(axis, -1);
        checkSeam(axis, -sizes[axis] * ChunkSize - 1);
    }
}

void testProvisionalNeighbor() {
    World world;
    const GridPosition owner = {RegionWidth * ChunkSize - 1, 1, 1};
    place(world, owner, BlockType::Grass);
    const GridPosition chunk = splitBlockPosition(owner).chunk;
    const ChunkSurface provisional = buildChunkSurface(world, chunk);
    validate(world, chunk, provisional);
    assert(provisional.faces.size() == 6 && provisional.missingNeighborFaces == 1);
    assert(countRegions(world) == 1);
    assert(ensureRegion(world, {1, 0, 0}));
    const ChunkSurface knownAir = buildChunkSurface(world, chunk);
    validate(world, chunk, knownAir);
    assert(knownAir.faces.size() == 6 && knownAir.missingNeighborFaces == 0);
    assert(setBlock(world, owner.x + 1, 1, 1, BlockType::Dirt));
    const ChunkSurface hidden = buildChunkSurface(world, chunk);
    validate(world, chunk, hidden);
    assert(hidden.faces.size() == 5);
    assert(removeRegion(world, {1, 0, 0}));
    const ChunkSurface missingAgain = buildChunkSurface(world, chunk);
    validate(world, chunk, missingAgain);
    assert(missingAgain.faces.size() == 6 && missingAgain.missingNeighborFaces == 1);
    assert(countBlocks(world) == 1);
}

void testFullChunkAndHalo() {
    World world;
    const std::array<GridPosition, 7> regions = {{{0, 0, 0}, {-1, 0, 0}, {1, 0, 0},
        {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}}};
    for (const GridPosition& region : regions) assert(ensureRegion(world, region));
    for (int y = 0; y < ChunkSize; ++y) {
        for (int z = 0; z < ChunkSize; ++z) {
            for (int x = 0; x < ChunkSize; ++x) assert(setBlock(world, x, y, z, BlockType::Dirt));
        }
    }
    const ChunkSurface full = buildChunkSurface(world, {0, 0, 0});
    validate(world, {0, 0, 0}, full);
    const std::size_t expected = 6 * static_cast<std::size_t>(ChunkSize) * ChunkSize;
    assert(full.faces.size() == expected && full.solidBlocks == ChunkCellCount);
    assert(full.missingNeighborFaces == 0);
    for (const ExposedFace& face : full.faces) {
        switch (face.direction) {
            case FaceDirection::PositiveX: assert(face.block.x == ChunkSize - 1); break;
            case FaceDirection::NegativeX: assert(face.block.x == 0); break;
            case FaceDirection::PositiveY: assert(face.block.y == ChunkSize - 1); break;
            case FaceDirection::NegativeY: assert(face.block.y == 0); break;
            case FaceDirection::PositiveZ: assert(face.block.z == ChunkSize - 1); break;
            case FaceDirection::NegativeZ: assert(face.block.z == 0); break;
        }
    }
    for (int a = 0; a < ChunkSize; ++a) {
        for (int b = 0; b < ChunkSize; ++b) {
            assert(setBlock(world, -1, a, b, BlockType::Grass));
            assert(setBlock(world, ChunkSize, a, b, BlockType::Grass));
            assert(setBlock(world, a, -1, b, BlockType::Grass));
            assert(setBlock(world, a, ChunkSize, b, BlockType::Grass));
            assert(setBlock(world, a, b, -1, BlockType::Grass));
            assert(setBlock(world, a, b, ChunkSize, BlockType::Grass));
        }
    }
    const ChunkSurface enclosed = buildChunkSurface(world, {0, 0, 0});
    validate(world, {0, 0, 0}, enclosed);
    assert(enclosed.solidBlocks == ChunkCellCount && enclosed.faces.empty());
}

void testCoordinateBoundary() {
    for (int value : {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
        World world;
        place(world, {value, 1, 1}, BlockType::Dirt);
        const GridPosition chunk = splitBlockPosition({value, 1, 1}).chunk;
        const ChunkSurface edge = buildChunkSurface(world, chunk);
        validate(world, chunk, edge);
        assert(edge.solidBlocks == 1 && edge.faces.size() == 6);
        assert(edge.coordinateBoundaryFaces == 1 && edge.missingNeighborFaces == 0);
    }
}

void testScene() {
    World world;
    assert(initializeTestWorld(world));
    const std::array<GridPosition, 4> chunks = {{{-1, 0, -1}, {0, 0, -1}, {-1, 0, 0}, {0, 0, 0}}};
    const std::array<std::size_t, 4> faceCounts = {12, 17, 17, 32};
    const std::array<std::size_t, 4> blockCounts = {4, 6, 6, 11};
    std::size_t faces = 0; std::size_t solids = 0; std::size_t missing = 0;
    std::set<FaceKey> unique;
    for (std::size_t i = 0; i < chunks.size(); ++i) {
        const ChunkSurface surface = buildChunkSurface(world, chunks[i]);
        validate(world, chunks[i], surface);
        assert(surface.faces.size() == faceCounts[i] && surface.solidBlocks == blockCounts[i]);
        for (const ExposedFace& face : surface.faces) assert(unique.insert(keyOf(face)).second);
        faces += surface.faces.size(); solids += surface.solidBlocks; missing += surface.missingNeighborFaces;
    }
    assert(faces == 78 && solids == 27 && missing == 0);
    assert(countRegions(world) == 4 && countBlocks(world) == 27);
    std::cout << "Surface fixture: 27 blocks; 78 faces; 0 missing-neighbor faces" << '\n';
}

} // namespace

int run() {
    testMissingEmptyAndRange();
    testInsideChunk();
    testSeams();
    testProvisionalNeighbor();
    testFullChunkAndHalo();
    testCoordinateBoundary();
    testScene();
    std::cout << "Surface tests passed; descriptors, opaque neighbors, seams, provisional faces and coordinate bounds" << '\n';
    return 0;
return 0;
}
const bool registered=test_harness::add("surface",run);
}
