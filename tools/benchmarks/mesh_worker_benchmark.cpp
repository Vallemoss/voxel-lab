// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/geometry/Mesh.hpp"
#include "terrain/TerrainRegions.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <iostream>
#include <semaphore>
#include <thread>
#include <string_view>

namespace {
constexpr std::size_t Capacity = 32;
using Keys = std::array<GridPosition, Capacity>;
using Output = std::array<ChunkMeshData, Capacity>;

// Benchmark only. The caller owns an immutable world and joins every batch before reuse.
class MeshPair {
    const World& world;
    const Keys& keys;
    std::binary_semaphore start{0}, done{0};
    std::atomic<std::size_t> cursor{0};
    std::atomic<bool> failed{false};
    std::size_t first = 0, count = 0;
    Output* output = nullptr;
    std::jthread worker;

    void consume() noexcept {
        try {
            for (;;) {
                const auto slot = cursor.fetch_add(1, std::memory_order_relaxed);
                if (slot >= count) break;
                (*output)[slot] = buildChunkMesh(world, keys[first + slot]);
            }
        } catch (...) {
            failed = true;
        }
    }

public:
    MeshPair(const World& source, const Keys& positions)
        : world(source), keys(positions), worker([this](std::stop_token stop) {
            for (;;) {
                start.acquire();
                if (stop.stop_requested()) break;
                consume();
                done.release();
            }
        }) {}

    ~MeshPair() {
        worker.request_stop();
        start.release();
        worker.join();
    }

    bool run(std::size_t offset, std::size_t length, Output& target) {
        if (!length || length > Capacity || offset > Capacity - length) return false;
        first = offset;
        count = length;
        output = &target;
        cursor = 0;
        failed = false;
        start.release();
        consume();
        done.acquire();
        output = nullptr;
        return !failed;
    }
};

bool equal(const ChunkMeshData& a, const ChunkMeshData& b) {
    if (a.status != SurfaceStatus::Ready || b.status != a.status || a.indices != b.indices ||
        a.vertices.size() != b.vertices.size() || a.opaqueBlocks != b.opaqueBlocks ||
        a.representedBlocks != b.representedBlocks || a.localBounds.min != b.localBounds.min ||
        a.localBounds.max != b.localBounds.max || a.localBounds.present != b.localBounds.present ||
        a.missingNeighborFaces != b.missingNeighborFaces ||
        a.coordinateBoundaryFaces != b.coordinateBoundaryFaces) return false;
    for (std::size_t i = 0; i < a.materials.size(); ++i)
        if (a.materials[i].firstIndex != b.materials[i].firstIndex ||
            a.materials[i].indexCount != b.materials[i].indexCount) return false;
    for (std::size_t i = 0; i < a.vertices.size(); ++i) {
        const auto& l = a.vertices[i];
        const auto& r = b.vertices[i];
        if (l.x != r.x || l.y != r.y || l.z != r.z || l.u != r.u || l.v != r.v || l.stone != r.stone || l.normal != r.normal || l.material != r.material) return false;
    }
    return true;
}
}

int main(int argc, char** argv) {
    const bool check = argc == 2 && std::string_view(argv[1]) == "--check";
    if (argc > 1 && !check) return 1;
    TerrainRegionSet terrain;
    for (int x : {-1,0}) for (int z : {-1,0})
        if (activateTerrainRegion(terrain,{x,0,z}) != TerrainRegionStatus::Generated) return 2;
    Keys keys{};
    std::size_t next = 0;
    for (int x = -2; x < 2; ++x) for (int y = 0; y < 2; ++y)
        for (int z = -2; z < 2; ++z) keys[next++] = {x,y,z};
    const auto& world = terrain.active;
    Output reference;
    for (std::size_t i = 0; i < Capacity; ++i) reference[i] = buildChunkMesh(world,keys[i]);
    MeshPair pair(world,keys);
    Output output;
    if (pair.run(0,0,output) || pair.run(Capacity,1,output)) return 3;

    std::cout << "round,batch,threads,chunks,ms\n";
    for (int round = 0; round <= (check ? 0 : 11); ++round) {
        for (std::size_t batch : {2,8,32}) {
            for (int pass = 0; pass < 2; ++pass) {
                const bool parallel = (round + pass) % 2 != 0;
                double ms = 0;
                for (std::size_t i = 0; i < Capacity; i += batch) {
                    const auto start = std::chrono::steady_clock::now();
                    if (parallel) {
                        if (!pair.run(i,batch,output)) return 4;
                    } else {
                        for (std::size_t j = 0; j < batch; ++j)
                            output[j] = buildChunkMesh(world,keys[i+j]);
                    }
                    ms += std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                    for (std::size_t j = 0; j < batch; ++j) {
                        if (!equal(output[j],reference[i+j])) return 5;
                        output[j] = {};
                    }
                }
                if (round) std::cout << round << ',' << batch << ',' << 1 + parallel << ',' << Capacity << ',' << ms << '\n';
            }
        }
    }
}
