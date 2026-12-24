// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_GPU_TIMING_HPP
#define VOXEL_LAB_GPU_TIMING_HPP

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <vector>

constexpr std::size_t GpuTimingHardSampleLimit = 1000000;
enum class GpuTimingStatus { Pending, Ready, Skipped, Unavailable };
struct GpuTimingSample {
    GpuTimingStatus status = GpuTimingStatus::Pending;
    std::uint64_t nanoseconds = 0;
};
struct GpuTimingSession {
    std::size_t limit = 0;
    bool finalized = false;
    std::vector<GpuTimingSample> samples;
};
struct GpuTimingStatistics {
    std::size_t ready = 0, skipped = 0, unavailable = 0, pending = 0;
    long double totalNanoseconds = 0.0L;
    std::uint64_t maxNanoseconds = 0;
};

bool beginGpuTiming(GpuTimingSession& session, std::size_t capacity);
bool appendGpuTimingSample(GpuTimingSession& session, bool queryIssued);
bool recordGpuTimingResult(GpuTimingSession& session, std::size_t sample, std::uint64_t nanoseconds);
bool markGpuTimingUnavailable(GpuTimingSession& session, std::size_t sample);
bool gpuCounterLatencySafe(int counterBits, double secondsSinceIssue);
void finalizeGpuTiming(GpuTimingSession& session);
bool validFinalGpuTiming(const GpuTimingSession& session);
GpuTimingStatistics gpuTimingStatistics(const GpuTimingSession& session);
const char* gpuTimingStatusName(GpuTimingStatus status);
bool writeGpuTimingCsv(std::ostream& output, const GpuTimingSession& session);

#endif