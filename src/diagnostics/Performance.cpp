// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Performance.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace {

// Keep interval and session statistics consistent
void accumulateSample(FrameStatistics& statistics, double frameSeconds, const RenderCounters& counters) {
    ++statistics.sampleCount;
    statistics.elapsedSeconds += frameSeconds;
    statistics.maxFrameSeconds = std::max(statistics.maxFrameSeconds, frameSeconds);
    statistics.lastFrame = counters;
}

} // namespace

void recordIndexedDraw(RenderCounters& counters, std::size_t indexCount) {
    ++counters.drawCalls;
    counters.indicesSubmitted += indexCount;
}

void recordLineDraw(RenderCounters& counters, std::size_t vertexCount) {
    ++counters.drawCalls;
    counters.lineVerticesSubmitted += vertexCount;
}

std::size_t submittedTriangles(const RenderCounters& counters) {
    return counters.indicesSubmitted / 3 + counters.nonIndexedTriangles;
}

bool recordFrameSample(PerformanceState& performance, double frameSeconds, const RenderCounters& counters) {
    if (!std::isfinite(frameSeconds) || frameSeconds <= 0.0) {
        return false;
    }
    accumulateSample(performance.window, frameSeconds, counters);
    accumulateSample(performance.session, frameSeconds, counters);
    return true;
}

bool performanceReportReady(const PerformanceState& performance) {
    return performance.window.sampleCount > 0
        && performance.window.elapsedSeconds >= PerformanceReportIntervalSeconds;
}

void resetPerformanceWindow(PerformanceState& performance) {
    performance.window = FrameStatistics{};
}

double framesPerSecond(const FrameStatistics& statistics) {
    if (statistics.sampleCount == 0 || statistics.elapsedSeconds <= 0.0) {
        return 0.0;
    }
    return static_cast<double>(statistics.sampleCount) / statistics.elapsedSeconds;
}

double averageFrameMilliseconds(const FrameStatistics& statistics) {
    if (statistics.sampleCount == 0) {
        return 0.0;
    }
    return 1000.0 * statistics.elapsedSeconds / static_cast<double>(statistics.sampleCount);
}

std::string formatPerformanceTitle(const FrameStatistics& statistics) {
    if (statistics.sampleCount == 0) {
        return "Voxel Lab | warming up";
    }
    std::ostringstream title;
    title.imbue(std::locale::classic());
    title << "Voxel Lab | " << std::fixed << std::setprecision(1)
        << framesPerSecond(statistics) << " FPS | avg " << std::setprecision(2)
        << averageFrameMilliseconds(statistics) << " ms | max "
        << statistics.maxFrameSeconds * 1000.0 << " ms | blocks "
        << statistics.lastFrame.blocksSubmitted << " | draws "
        << statistics.lastFrame.drawCalls << " | tris "
        << submittedTriangles(statistics.lastFrame);
    if (statistics.lastFrame.lineVerticesSubmitted != 0) {
        title << " | line verts " << statistics.lastFrame.lineVerticesSubmitted;
    }
    if (statistics.lastFrame.meshesConsidered != 0) {
        title << " | meshes " << statistics.lastFrame.meshesSubmitted << '/'
            << statistics.lastFrame.meshesConsidered << " | culled " << statistics.lastFrame.meshesCulled;
    }
    if(statistics.lastFrame.viewDistanceChunks)title<<" | view "<<statistics.lastFrame.viewDistanceChunks<<" | prepared "<<statistics.lastFrame.horizonPreparedChunks<<" | presented "<<statistics.lastFrame.horizonCoverageChunks<<" | fallback "<<statistics.lastFrame.horizonFallbackChunks<<" | far "<<statistics.lastFrame.horizonTilesSubmitted<<" | far pending "<<statistics.lastFrame.horizonPending;
    return title.str();
}
