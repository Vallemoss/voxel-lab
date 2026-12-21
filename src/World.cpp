// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "World.hpp"

namespace {

RegionKey regionKey(const GridPosition& position) {
    return {position.x, position.y, position.z};
}

GridPosition blockRegion(int x, int y, int z) {
    return splitChunkPosition(splitBlockPosition({x, y, z}).chunk).region;
}

// Only test-scene construction creates regions while placing its cells
bool writeSceneBlock(World& world, int x, int y, int z, BlockType type) {
    const GridPosition block = {TestSceneOrigin.x + x, TestSceneOrigin.y + y, TestSceneOrigin.z + z};
    return ensureRegion(world, blockRegion(block.x, block.y, block.z))
        && setBlock(world, block.x, block.y, block.z, type);
}

} // namespace

bool ensureRegion(World& world, const GridPosition& position) {
    const RegionKey key = regionKey(position);
    if (world.regions.find(key) != world.regions.end()) {
        return true;
    }
    if (world.regions.size() >= WorldRegionLimit) {
        return false;
    }
    // Construct the large Region directly inside its map node
    const auto inserted = world.regions.try_emplace(key);
    inserted.first->second.position = position;
    return true;
}

bool removeRegion(World& world, const GridPosition& position) {
    return world.regions.erase(regionKey(position)) != 0;
}

const Region* findRegion(const World& world, const GridPosition& position) {
    const auto found = world.regions.find(regionKey(position));
    if (found == world.regions.end()) {
        return nullptr;
    }
    return &found->second;
}

std::size_t countRegions(const World& world) {
    return world.regions.size();
}

BlockQuery queryBlock(const World& world, int x, int y, int z) {
    const Region* region = findRegion(world, blockRegion(x, y, z));
    if (region == nullptr) {
        return {BlockQueryStatus::RegionMissing, BlockType::Air};
    }
    return {BlockQueryStatus::Available, getRegionBlock(*region, x, y, z)};
}

BlockType getBlock(const World& world, int x, int y, int z) {
    return queryBlock(world, x, y, z).type;
}

bool setBlock(World& world, int x, int y, int z, BlockType type) {
    const auto found = world.regions.find(regionKey(blockRegion(x, y, z)));
    if (found == world.regions.end()) {
        return false;
    }
    return setRegionBlock(found->second, x, y, z, type);
}

// Replace the fixture; a capacity failure leaves an empty world
bool initializeTestWorld(World& world) {
    world.regions.clear();
    for (int z = 0; z < TestSceneDepth; ++z) {
        for (int x = 0; x < TestSceneWidth; ++x) {
            if (!writeSceneBlock(world, x, 0, z, BlockType::Grass)) {
                world.regions.clear();
                return false;
            }
        }
    }
    const int centerX = TestSceneWidth / 2;
    const int centerZ = TestSceneDepth / 2;
    if (!writeSceneBlock(world, centerX, 1, centerZ, BlockType::Dirt)
        || !writeSceneBlock(world, centerX, 2, centerZ, BlockType::Grass)) {
        world.regions.clear();
        return false;
    }
    return true;
}

// Count all present regions, including cells outside the display fixture
std::size_t countBlocks(const World& world) {
    std::size_t count = 0;
    for (const auto& entry : world.regions) {
        count += countRegionBlocks(entry.second);
    }
    return count;
}