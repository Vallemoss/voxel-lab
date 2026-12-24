// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BenchmarkScene.hpp"
#include "player/PlayerTestScene.hpp"
#include "world/World.hpp"

namespace {
const BenchmarkSceneSpec arena{"arena", "player_arena_v1", {32,36,40}, {0,0,0},
    45.0f, 0.1f, 100.0f, 4, 1055, 4, 1055, 4540};
const BenchmarkSceneSpec islands8{"islands8", "islands_grid8_v1", {112,104,112}, {32,24,32},
    45.0f, 0.1f, 250.0f, 8, 216, 8, 208, 864};
const BenchmarkSceneSpec islands64{"islands64", "islands_grid64_v1", {112,104,112}, {32,24,32},
    45.0f, 0.1f, 250.0f, 8, 1728, 64, 1664, 6912};
} // namespace

const BenchmarkSceneSpec* benchmarkSceneSpec(BenchmarkScene scene) {
    switch (scene) {
        case BenchmarkScene::Arena: return &arena;
        case BenchmarkScene::Islands8: return &islands8;
        case BenchmarkScene::Islands64: return &islands64;
    }
    return nullptr;
}

bool initializeBenchmarkScene(World& world, BenchmarkScene scene) {
    if (benchmarkSceneSpec(scene) == nullptr) return false;
    if (scene == BenchmarkScene::Arena) return initializePlayerTestWorld(world);
    // This workload deliberately fits the existing 8-region, 4x4x4-chunk space
    if (WorldRegionLimit < 8 || ChunkSize != 16
        || RegionWidth != 2 || RegionHeight != 2 || RegionDepth != 2) return false;
    clearWorld(world);
    for (int z = 0; z < 2; ++z) for (int y = 0; y < 2; ++y) for (int x = 0; x < 2; ++x) {
        if (!ensureRegion(world, {x,y,z})) { clearWorld(world); return false; }
    }
    const int count = scene == BenchmarkScene::Islands8 ? 2 : 4;
    for (int z = 0; z < count; ++z) for (int y = 0; y < count; ++y) for (int x = 0; x < count; ++x) {
        // Eight islands use the outer corners of the same extent as the 64-island grid
        const int cx = count == 2 ? x * 3 : x;
        const int cy = count == 2 ? y * 3 : y;
        const int cz = count == 2 ? z * 3 : z;
        for (int dz = 7; dz <= 9; ++dz) for (int dy = 7; dy <= 9; ++dy) for (int dx = 7; dx <= 9; ++dx) {
            if (!setBlock(world, cx*ChunkSize+dx, cy*ChunkSize+dy, cz*ChunkSize+dz, BlockType::Grass)) {
                clearWorld(world); return false;
            }
        }
    }
    return true;
}