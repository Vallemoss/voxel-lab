// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_BENCHMARK_HPP
#define VOXEL_LAB_BENCHMARK_HPP

#include "Performance.hpp"
#include "terrain/Terrain.hpp"
#include "render/materials/TextureQuality.hpp"
#include "BenchmarkScene.hpp"
#include <filesystem>
#include <optional>
#include <utility>
#include <vector>

struct GpuTimingSession;

enum class BenchmarkCase { Overview, Away };
struct BenchmarkCommand {
    bool valid=false;
    bool enabled=false;
    bool help=false;
    bool resume=false, holdSprint=false, normalY=false;
    bool developer=false, toggleSprint=false, invertY=false;
    std::optional<TerrainProfile> world;
    std::optional<TextureQuality> textureQuality;
    std::optional<int> viewDistance;
    std::optional<std::uint32_t> seed;
    std::optional<std::filesystem::path> loadWorld, saveWorld;
    BenchmarkCase scene=BenchmarkCase::Overview;
    BenchmarkScene workload=BenchmarkScene::Arena;
    int swapInterval=1;
    bool frustumCullingEnabled=true;
    bool gpuTimingEnabled=false;
    bool hostTimingEnabled=false;
    const char* error=nullptr;
};
BenchmarkCommand parseBenchmarkArguments(int argc,const char* const* argv);
const char* benchmarkCaseName(BenchmarkCase scene);

constexpr std::size_t BenchmarkHardSampleLimit=1000000;
struct BenchmarkPlan {
    double warmupSeconds=2.0;
    double captureSeconds=10.0;
    std::size_t maxSamples=100000;
};
enum class BenchmarkPhase { WarmingUp, Capturing, Completed, Aborted };
enum class BenchmarkAbort { None, InvalidInterval, CountersChanged, SampleLimit, FocusLost,
    FramebufferChanged, WindowClosed, GraphicsError, GpuTimingError, InvalidHostTiming };
struct BenchmarkSample {
    double seconds=0.0;
    RenderCounters counters;
    std::optional<double> hostDrawSeconds;
};
struct BenchmarkSession {
    BenchmarkPlan plan;
    bool hostTimingEnabled=false;
    BenchmarkPhase phase=BenchmarkPhase::Aborted;
    BenchmarkAbort reason=BenchmarkAbort::None;
    double warmedSeconds=0.0;
    PerformanceState performance;
    std::vector<BenchmarkSample> samples;
};

// Reserve outside measurement; invalid plan/allocation failure preserves the old session
bool beginBenchmark(BenchmarkSession& session,const BenchmarkPlan& plan,bool hostTimingEnabled=false);
bool recordBenchmarkInterval(BenchmarkSession& session,double seconds,const RenderCounters& counters,
    std::optional<double> hostDrawSeconds=std::nullopt);
void abortBenchmark(BenchmarkSession& session,BenchmarkAbort reason);
const char* benchmarkAbortName(BenchmarkAbort reason);

using BenchmarkMetadata=std::vector<std::pair<std::string,std::string>>;
// Unique child directory, no overwrite; publish summary only after the CSV is complete
bool saveBenchmark(const std::filesystem::path& root,BenchmarkCase scene,const BenchmarkSession& session,
    const BenchmarkMetadata& metadata,std::filesystem::path& savedDirectory,std::string& error,
    const GpuTimingSession* gpuTiming=nullptr);

#endif
