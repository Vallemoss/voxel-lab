// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "PlayerTestScene.hpp"

namespace {

// Deterministic test geometry, not procedural terrain
BlockType sceneBlock(int x, int y, int z) {
    if (y == PlayerSceneFloorY) {
        const bool pit = x >= -8 && x <= -7 && z >= 4 && z <= 5;
        return pit ? BlockType::Air : BlockType::Grass;
    }
    if (x == 0 && z == 0 && y == 9) return BlockType::Dirt;
    if (x == 0 && z == 0 && y == 10) return BlockType::Grass;
    if (x == -4 && z >= -3 && z <= 3 && y >= 9 && y <= 11) return BlockType::Dirt;
    if (x >= 3 && x <= 5 && z >= 0 && z <= 2 && y == 11) return BlockType::Dirt;
    if (x == 2 && z >= -4 && z <= -2 && y == 9) return BlockType::Dirt;
    return BlockType::Air;
}

bool arenaRegion(const GridPosition& region) {
    return (region.x == -1 || region.x == 0) && region.y == 0
        && (region.z == -1 || region.z == 0);
}

} // namespace

bool restorePlayerTestRegion(World& world, const GridPosition& region) {
    if (!arenaRegion(region) || findRegion(world, region) != nullptr || !ensureRegion(world, region)) return false;
    for (int y = PlayerSceneFloorY; y <= 11; ++y) {
        for (int z = -PlayerSceneHalfSize; z < PlayerSceneHalfSize; ++z) {
            for (int x = -PlayerSceneHalfSize; x < PlayerSceneHalfSize; ++x) {
                const auto owner = splitChunkPosition(splitBlockPosition({x, y, z}).chunk).region;
                if (!samePosition(owner, region)) continue;
                const auto type = sceneBlock(x, y, z);
                if (type != BlockType::Air && !setBlock(world, x, y, z, type)) return false;
            }
        }
    }
    return true;
}

bool initializePlayerTestWorld(World& world) {
    clearWorld(world);
    for (int z : {-1, 0}) for (int x : {-1, 0}) {
        if (!restorePlayerTestRegion(world, {x, 0, z})) {
            clearWorld(world);
            return false;
        }
    }
    return true;
}