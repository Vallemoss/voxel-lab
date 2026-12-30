// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/TerrainChunk.hpp"
#include "terrain/TerrainRegions.hpp"
#include "render/geometry/Mesh.hpp"

#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

bool sample(const TerrainSettings& settings, int round) {
    std::vector<Chunk> chunks(64);
    const auto start = Clock::now();
    int index = 0;
    for (int y = 0; y < 4; ++y) for (int z = -2; z < 2; ++z) for (int x = -2; x < 2; ++x) {
        if (sampleTerrainChunk(settings, {x,y,z}, chunks[index++]) != TerrainChunkStatus::Ready)
            return false;
    }
    const auto end = Clock::now();
    // Consume every cell outside the timed span. This checksum only flags fixture changes.
    std::uint64_t fingerprint = 0;
    std::size_t blocks = 0;
    for (const auto& chunk : chunks) for (auto type : chunk.blocks) {
        fingerprint = fingerprint * 131 + static_cast<unsigned>(type);
        blocks += type != BlockType::Air;
    }
    TerrainRegionSet world(settings);
    for (int y : {0,1}) for (int z : {-1,0}) for (int x : {-1,0})
        if (activateTerrainRegion(world, {x,y,z}) != TerrainRegionStatus::Generated) return false;
    if (blocks != countBlocks(world.active)) return false;
    std::size_t faces = 0;
    const auto meshStart = Clock::now();
    for (int y = 0; y < 4; ++y) for (int z = -2; z < 2; ++z) for (int x = -2; x < 2; ++x) {
        const auto mesh = buildChunkMesh(world.active, {x,y,z});
        if (mesh.status != SurfaceStatus::Ready) return false;
        faces += mesh.indices.size()/6;
    }
    const auto meshEnd = Clock::now();
    if (round) {
        std::cout << terrainName(settings.profile) << ',' << round << ',' << settings.seed << ','
                  << blocks << ',' << faces << ',' << fingerprint << ','
                  << std::chrono::duration<double,std::milli>(end-start).count() << ','
                  << std::chrono::duration<double,std::milli>(meshEnd-meshStart).count() << '\n';
    }
    return true;
}
}

int main() {
    const std::array profiles{TerrainProfile::Classic, TerrainProfile::Uplands, TerrainProfile::Strata, TerrainProfile::Hollows, TerrainProfile::FrontierLegacy, TerrainProfile::Frontier};
    std::cout << "profile,round,seed,blocks,faces,fingerprint,generation_ms,mesh_ms\n"
              << std::setprecision(10);
    for (int round = 0; round <= 9; ++round)
        for (std::size_t i = 0; i < profiles.size(); ++i)
            if (!sample(terrainPreset(profiles[(i+round)%profiles.size()], 1337), round)) return 1;
}
