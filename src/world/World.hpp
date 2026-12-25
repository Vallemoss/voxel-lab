// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_WORLD_HPP
#define VOXEL_LAB_WORLD_HPP

#include "Region.hpp"
#include "WorldChanges.hpp"

#include <array>
#include <cstddef>
#include <limits>
#include <map>

// Finite display fixture; these bounds no longer limit world queries
constexpr int TestSceneWidth = 5;
constexpr int TestSceneHeight = 3;
constexpr int TestSceneDepth = 5;
// Leave known Air below the fixture while SceneSpace preserves its rendered position
constexpr GridPosition TestSceneOrigin = {-2, 8, -2};
static_assert(TestSceneWidth >= 3 && TestSceneHeight >= 3 && TestSceneDepth >= 3, "The test scene needs at least three cells on each axis");
static_assert(static_cast<long long>(TestSceneOrigin.x) + TestSceneWidth - 1 <= std::numeric_limits<int>::max()
    && static_cast<long long>(TestSceneOrigin.y) + TestSceneHeight - 1 <= std::numeric_limits<int>::max()
    && static_cast<long long>(TestSceneOrigin.z) + TestSceneDepth - 1 <= std::numeric_limits<int>::max(), "Test-scene coordinates must fit in int");
constexpr std::size_t TestSceneCellCount = static_cast<std::size_t>(TestSceneWidth) * TestSceneHeight * TestSceneDepth;

// Bound the number of resident regions, not total process memory
constexpr std::size_t WorldRegionLimit = 8;
static_assert(WorldRegionLimit > 0, "The region limit must be positive");
using RegionKey = std::array<int, 3>;

enum class BlockQueryStatus {
    Available,
    RegionMissing
};

struct BlockQuery {
    BlockQueryStatus status = BlockQueryStatus::RegionMissing;
    BlockType type = BlockType::Air;
};

// Mutate through the functions below; key and Region::position must agree
struct World {
    std::map<RegionKey, Region> regions;
    WorldChanges changes;
    int minimumY=std::numeric_limits<int>::min(),maximumY=std::numeric_limits<int>::max();

    World() = default;
    World(const World&) = delete;
    World& operator=(const World&) = delete;
};

bool ensureRegion(World& world, const GridPosition& position);
bool removeRegion(World& world, const GridPosition& position);
const Region* findRegion(const World& world, const GridPosition& position);
std::size_t countRegions(const World& world);
BlockQuery queryBlock(const World& world, int x, int y, int z);
// Convenience for callers that intentionally treat missing regions as empty
BlockType getBlock(const World& world, int x, int y, int z);
// Writes require an existing region; they never allocate one implicitly
bool setBlock(World& world, int x, int y, int z, BlockType type);
// Clear through this function so removed GPU meshes can be invalidated
void clearWorld(World& world);
void markAllChunksChanged(World& world);
bool initializeTestWorld(World& world);
std::size_t countBlocks(const World& world);

#endif
