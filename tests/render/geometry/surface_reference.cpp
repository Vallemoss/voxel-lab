// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/geometry/Surface.hpp"
#include "world/World.hpp"
#include <cassert>
#include <limits>
#include <random>
namespace voxel_tests::surface_reference {
namespace {
// Independent oracle using global queries, including all six chunk seams.
void compare(const World& world, GridPosition chunk) {
    const auto actual = buildChunkSurface(world, chunk);
    assert(actual.status == SurfaceStatus::Ready);
    constexpr GridPosition steps[] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    std::size_t solids = 0, index = 0, missing = 0, boundary = 0;
    for (int y = 0; y < ChunkSize; ++y)
        for (int z = 0; z < ChunkSize; ++z)
            for (int x = 0; x < ChunkSize; ++x) {
                const GridPosition pos{chunk.x*ChunkSize+x, chunk.y*ChunkSize+y, chunk.z*ChunkSize+z};
                const auto type = getBlock(world, pos.x, pos.y, pos.z);
                if (type == BlockType::Air) continue;
                ++solids;
                int direction = -1;
                for (auto step : steps) {
                    ++direction;
                    const auto nx = static_cast<long long>(pos.x) + step.x;
                    const auto ny = static_cast<long long>(pos.y) + step.y;
                    const auto nz = static_cast<long long>(pos.z) + step.z;
                    const auto fits = [](long long n) {
                        return n >= std::numeric_limits<int>::min() && n <= std::numeric_limits<int>::max();
                    };
                    if (!fits(nx) || !fits(ny) || !fits(nz)) ++boundary;
                    else {
                        const auto q = queryBlock(world, int(nx), int(ny), int(nz));
                        if (q.status == BlockQueryStatus::RegionMissing) ++missing;
                        else if (q.type != BlockType::Air) continue;
                    }
                    assert(index < actual.faces.size());
                    const auto& f = actual.faces[index++];
                    assert(samePosition(pos, f.block) && int(f.direction) == direction && f.type == type);
                }
            }
    assert(index == actual.faces.size() && solids == actual.solidBlocks);
    assert(missing == actual.missingNeighborFaces && boundary == actual.coordinateBoundaryFaces);
}
}

int run() {
    World world;
    std::mt19937 random(1337);
    for (int ry : {-1,0}) for (int rz : {-1,0}) for (int rx : {-1,0}) {
        assert(ensureRegion(world, {rx,ry,rz}));
        for (auto& chunk : world.regions.at({rx,ry,rz}).chunks)
            for (auto& cell : chunk.blocks) cell = static_cast<BlockType>(random() % 4);
    }
    for (int y = -2; y < 2; ++y) for (int z = -2; z < 2; ++z)
        for (int x = -2; x < 2; ++x) compare(world, {x,y,z});
    assert(removeRegion(world,{0,0,0}));
    compare(world,{-1,0,0});
    compare(world,{0,-1,0});
    compare(world,{0,0,-1});
    for (int edge : {std::numeric_limits<int>::min(),std::numeric_limits<int>::max()}) {
        World remote;
        const auto chunk = splitBlockPosition({edge,edge,edge}).chunk;
        assert(ensureRegion(remote,splitChunkPosition(chunk).region));
        assert(setBlock(remote,edge,edge,edge,BlockType::Grass));
        compare(remote,chunk);
    }
return 0;
}
const bool registered=test_harness::add("surface_reference",run);
}
