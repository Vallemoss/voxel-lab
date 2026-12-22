// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_RENDER_BENCHMARK_HPP
#define VOXEL_LAB_RENDER_BENCHMARK_HPP

#include "Benchmark.hpp"
struct GLFWwindow;
struct RendererState;

// Static cached rendering only; main keeps ownership of the current context and renderer
int runRenderBenchmark(GLFWwindow* window,const RendererState& renderer,const BenchmarkCommand& command,
    const BenchmarkPlan& plan=BenchmarkPlan{});

#endif