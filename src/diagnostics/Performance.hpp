// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_PERFORMANCE_HPP
#define VOXEL_LAB_PERFORMANCE_HPP

#include <cstddef>
#include <string>

// Refresh the diagnostic display; frame samples are still collected every frame
constexpr double PerformanceReportIntervalSeconds = 0.5;
static_assert(PerformanceReportIntervalSeconds > 0.0, "The report interval must be positive");

struct RenderCounters {
    std::size_t blocksSubmitted = 0;
    std::size_t drawCalls = 0;
    std::size_t indicesSubmitted = 0;
    std::size_t lineVerticesSubmitted = 0;
    std::size_t meshesConsidered = 0;
    std::size_t meshesSubmitted = 0;
    std::size_t meshesCulled = 0;
    std::size_t nonIndexedTriangles = 0;
    int viewDistanceChunks=0,horizonCoverageChunks=-1,horizonPreparedChunks=-1,horizonFallbackChunks=-1;
    std::size_t horizonResident=0,horizonPending=0,horizonTilesSubmitted=0,horizonTriangles=0,horizonGpuBytes=0;
};

struct FrameStatistics {
    std::size_t sampleCount = 0;
    double elapsedSeconds = 0.0;
    double maxFrameSeconds = 0.0;
    RenderCounters lastFrame;
};

struct PerformanceState {
    FrameStatistics window;
    FrameStatistics session;
};

// GL_TRIANGLES submissions; call next to the actual indexed draw
void recordIndexedDraw(RenderCounters& counters, std::size_t indexCount);
void recordLineDraw(RenderCounters& counters, std::size_t vertexCount);
std::size_t submittedTriangles(const RenderCounters& counters);

bool recordFrameSample(PerformanceState& performance, double frameSeconds, const RenderCounters& counters);
bool performanceReportReady(const PerformanceState& performance);
void resetPerformanceWindow(PerformanceState& performance);
double framesPerSecond(const FrameStatistics& statistics);
double averageFrameMilliseconds(const FrameStatistics& statistics);
std::string formatPerformanceTitle(const FrameStatistics& statistics);

#endif
