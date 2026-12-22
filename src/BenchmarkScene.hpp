// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_BENCHMARK_SCENE_HPP
#define VOXEL_LAB_BENCHMARK_SCENE_HPP

#include <array>
#include <cstddef>

struct World;
enum class BenchmarkScene { Arena, Islands8, Islands64 };

// Expected fixture data; actual cached geometry is recorded separately
struct BenchmarkSceneSpec {
    const char* optionName;
    const char* sceneId;
    std::array<double, 3> renderEye;
    std::array<double, 3> renderTarget;
    float verticalFovDegrees;
    float nearPlane;
    float farPlane;
    std::size_t expectedRegions;
    std::size_t expectedOccupiedBlocks;
    std::size_t expectedMeshes;
    std::size_t expectedRepresentedBlocks;
    std::size_t expectedTriangles;
};

const BenchmarkSceneSpec* benchmarkSceneSpec(BenchmarkScene scene);
// Invalid scene/configuration preserves the old World; a construction failure clears it
bool initializeBenchmarkScene(World& world, BenchmarkScene scene);

#endif