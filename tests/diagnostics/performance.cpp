// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/Performance.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
namespace voxel_tests::performance {
#ifdef NDEBUG
#error "Performance data tests require active assertions"
#endif

namespace {

bool closeEnough(double actual, double expected) {
    return std::abs(actual - expected) < 0.000001;
}

bool sameStatistics(const FrameStatistics& first, const FrameStatistics& second) {
    return first.sampleCount == second.sampleCount
        && first.elapsedSeconds == second.elapsedSeconds
        && first.maxFrameSeconds == second.maxFrameSeconds
        && first.lastFrame.blocksSubmitted == second.lastFrame.blocksSubmitted
        && first.lastFrame.drawCalls == second.lastFrame.drawCalls
        && first.lastFrame.indicesSubmitted == second.lastFrame.indicesSubmitted
        && first.lastFrame.lineVerticesSubmitted == second.lastFrame.lineVerticesSubmitted
        && first.lastFrame.meshesConsidered == second.lastFrame.meshesConsidered
        && first.lastFrame.meshesSubmitted == second.lastFrame.meshesSubmitted
        && first.lastFrame.meshesCulled == second.lastFrame.meshesCulled;
}

void testEmptyState() {
    PerformanceState performance;
    assert(framesPerSecond(performance.window) == 0.0);
    assert(averageFrameMilliseconds(performance.window) == 0.0);
    assert(!performanceReportReady(performance));
    assert(formatPerformanceTitle(performance.window) == "Voxel Lab | warming up");
}

// Aggregate elapsed time, not the arithmetic mean of instantaneous FPS values
void testUnequalDurations() {
    PerformanceState performance;
    RenderCounters first;
    first.blocksSubmitted = 1;
    recordIndexedDraw(first, 36);
    RenderCounters second;
    second.blocksSubmitted = 1;
    recordIndexedDraw(second, 24);
    recordIndexedDraw(second, 6);
    recordIndexedDraw(second, 6);
    assert(recordFrameSample(performance, 0.010, first));
    assert(recordFrameSample(performance, 0.030, second));
    assert(performance.window.sampleCount == 2);
    assert(closeEnough(framesPerSecond(performance.window), 50.0));
    assert(closeEnough(averageFrameMilliseconds(performance.window), 20.0));
    assert(closeEnough(performance.window.maxFrameSeconds * 1000.0, 30.0));
    assert(performance.window.lastFrame.drawCalls == 3);
    assert(performance.window.lastFrame.indicesSubmitted == 36);
    assert(submittedTriangles(performance.window.lastFrame) == 12);
    assert(sameStatistics(performance.window, performance.session));
    const std::string title = formatPerformanceTitle(performance.window);
    assert(title.find("50.0 FPS") != std::string::npos);
    assert(title.find("avg 20.00 ms") != std::string::npos);
    assert(title.find("max 30.00 ms") != std::string::npos);
    assert(title.find("draws 3 | tris 12") != std::string::npos);
}

void testLineDraws() {
    RenderCounters counters;
    recordIndexedDraw(counters, 36);
    recordLineDraw(counters, 4);
    recordLineDraw(counters, 24);
    assert(counters.drawCalls == 3 && counters.lineVerticesSubmitted == 28);
    assert(counters.indicesSubmitted == 36 && submittedTriangles(counters) == 12);
    PerformanceState performance;
    assert(recordFrameSample(performance, 0.020, counters));
    assert(performance.window.lastFrame.lineVerticesSubmitted == 28);
    assert(formatPerformanceTitle(performance.window).find("draws 3 | tris 12 | line verts 28") != std::string::npos);
}

void testMeshCounters() {
    RenderCounters counters{0, 1, 0, 4, 4, 0, 4};
    PerformanceState performance;
    assert(recordFrameSample(performance, 0.01, counters));
    const auto& last = performance.session.lastFrame;
    assert(last.meshesConsidered == 4 && last.meshesSubmitted == 0 && last.meshesCulled == 4);
    assert(formatPerformanceTitle(performance.session).find("meshes 0/4 | culled 4") != std::string::npos);
    resetPerformanceWindow(performance);
    assert(performance.session.lastFrame.meshesCulled == 4);
}

void testReportAndPauseReset() {
    PerformanceState performance;
    RenderCounters counters;
    assert(recordFrameSample(performance, PerformanceReportIntervalSeconds / 4.0, counters));
    assert(!performanceReportReady(performance));
    assert(recordFrameSample(performance, PerformanceReportIntervalSeconds, counters));
    assert(performanceReportReady(performance));
    const FrameStatistics sessionBefore = performance.session;
    resetPerformanceWindow(performance);
    assert(performance.window.sampleCount == 0);
    assert(performance.window.elapsedSeconds == 0.0);
    assert(performance.window.maxFrameSeconds == 0.0);
    assert(!performanceReportReady(performance));
    assert(sameStatistics(performance.session, sessionBefore));
    assert(recordFrameSample(performance, 0.250, counters));
    assert(performance.window.sampleCount == 1);
    assert(closeEnough(averageFrameMilliseconds(performance.window), 250.0));
    assert(closeEnough(framesPerSecond(performance.window), 4.0));
    assert(performance.session.sampleCount == sessionBefore.sampleCount + 1);
}

void testInvalidSamples() {
    PerformanceState performance;
    RenderCounters counters;
    counters.blocksSubmitted = 7;
    counters.meshesConsidered = 4;
    counters.meshesSubmitted = 1;
    counters.meshesCulled = 3;
    assert(recordFrameSample(performance, 0.020, counters));
    const PerformanceState before = performance;
    assert(!recordFrameSample(performance, 0.0, counters));
    assert(!recordFrameSample(performance, -1.0, counters));
    assert(!recordFrameSample(performance, std::numeric_limits<double>::infinity(), counters));
    assert(!recordFrameSample(performance, -std::numeric_limits<double>::infinity(), counters));
    assert(!recordFrameSample(performance, std::numeric_limits<double>::quiet_NaN(), counters));
    assert(sameStatistics(performance.window, before.window));
    assert(sameStatistics(performance.session, before.session));
}

} // namespace

int run() {
    testEmptyState();
    testUnequalDurations();
    testLineDraws();
    testMeshCounters();
    testReportAndPauseReset();
    testInvalidSamples();
    std::cout << "Performance tests passed; aggregation, counters, reset and invalid samples" << '\n';
    return 0;
return 0;
}
const bool registered=test_harness::add("performance",run);
}
