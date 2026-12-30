// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/geometry/Mesh.hpp"
#include "terrain/TerrainRegions.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <string_view>
#include <vector>

namespace {
struct Scene {
    std::string_view label;
    TerrainRegionSet regions{};
    std::vector<GridPosition> chunks{};
};
bool prepare(Scene& scene) {
    if (scene.label == "hills") {
        for (int z : {-1,0}) for (int x : {-1,0})
            if (activateTerrainRegion(scene.regions, {x,0,z}) != TerrainRegionStatus::Generated) return false;
        for (int y = 0; y < 2; ++y) for (int z = -2; z < 2; ++z)
            for (int x = -2; x < 2; ++x) scene.chunks.push_back({x,y,z});
    } else {
        auto& world = scene.regions.active;
        if (!ensureRegion(world,{})) return false;
        auto& chunk = world.regions.begin()->second.chunks.front();
        for (int y = 0; y < ChunkSize; ++y) for (int z = 0; z < ChunkSize; ++z)
            for (int x = 0; x < ChunkSize; ++x)
                if (scene.label == "solid" || (scene.label == "checker" && (x+y+z)%2))
                    setChunkBlock(chunk,x,y,z,BlockType::Dirt);
        scene.chunks.assign(16, {});
    }
    return true;
}
}
int main() {
    Scene scenes[] = {{"hills"},{"air"},{"solid"},{"checker"}};
    for (auto& scene : scenes) if (!prepare(scene)) return 1;
    std::cout << "scene,round,chunks,faces,ms\n" << std::setprecision(10);
    for (int round = 0; round <= 9; ++round) {
        for (int j = 0; j < 4; ++j) {
            const auto& scene = scenes[(j+round)%4];
            std::size_t faces = 0;
            const auto start = std::chrono::steady_clock::now();
            for (auto chunk : scene.chunks) {
                const auto mesh = buildChunkMesh(scene.regions.active, chunk);
                if (mesh.status != SurfaceStatus::Ready) return 2;
                faces += mesh.indices.size()/6;
            }
            const auto elapsed = std::chrono::steady_clock::now()-start;
            if (round) std::cout << scene.label << ',' << round << ',' << scene.chunks.size() << ','
                                 << faces << ',' << std::chrono::duration<double,std::milli>(elapsed).count() << '\n';
        }
    }
}
