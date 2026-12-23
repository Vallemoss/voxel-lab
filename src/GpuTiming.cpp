// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "GpuTiming.hpp"
#include <algorithm>
#include <cmath>
#include <new>
#include <ostream>
#include <utility>

bool beginGpuTiming(GpuTimingSession& session, std::size_t capacity) {
    if (capacity == 0 || capacity > GpuTimingHardSampleLimit) return false;
    GpuTimingSession next;
    next.limit = capacity;
    try { next.samples.reserve(capacity); }
    catch (const std::bad_alloc&) { return false; }
    session = std::move(next);
    return true;
}

bool appendGpuTimingSample(GpuTimingSession& session, bool queryIssued) {
    if (session.finalized || session.limit == 0 || session.samples.size() >= session.limit) return false;
    session.samples.push_back({queryIssued ? GpuTimingStatus::Pending : GpuTimingStatus::Skipped, 0});
    return true;
}

bool recordGpuTimingResult(GpuTimingSession& session, std::size_t sample, std::uint64_t nanoseconds) {
    if (session.finalized || sample >= session.samples.size()
        || session.samples[sample].status != GpuTimingStatus::Pending) return false;
    session.samples[sample] = {GpuTimingStatus::Ready, nanoseconds};
    return true;
}

bool markGpuTimingUnavailable(GpuTimingSession& session, std::size_t sample) {
    if (session.finalized || sample >= session.samples.size()
        || session.samples[sample].status != GpuTimingStatus::Pending) return false;
    session.samples[sample] = {GpuTimingStatus::Unavailable, 0};
    return true;
}

bool gpuCounterLatencySafe(int counterBits, double secondsSinceIssue) {
    if (counterBits <= 0 || counterBits > 64 || !std::isfinite(secondsSinceIssue) || secondsSinceIssue < 0.0) return false;
    // Host issue-to-read latency bounds the query span; late results may have overflowed.
    return secondsSinceIssue < std::ldexp(1.0, counterBits) / 1000000000.0;
}

void finalizeGpuTiming(GpuTimingSession& session) {
    for (auto& sample : session.samples)
        if (sample.status == GpuTimingStatus::Pending) sample.status = GpuTimingStatus::Unavailable;
    session.finalized = true;
}

bool validFinalGpuTiming(const GpuTimingSession& session) {
    if (!session.finalized || session.limit == 0 || session.limit > GpuTimingHardSampleLimit
        || session.samples.size() > session.limit) return false;
    for (const auto& sample : session.samples) {
        if (sample.status != GpuTimingStatus::Ready && sample.status != GpuTimingStatus::Skipped
            && sample.status != GpuTimingStatus::Unavailable) return false;
        if (sample.status != GpuTimingStatus::Ready && sample.nanoseconds != 0) return false;
    }
    return true;
}

GpuTimingStatistics gpuTimingStatistics(const GpuTimingSession& session) {
    GpuTimingStatistics stats;
    for (const auto& sample : session.samples) {
        switch (sample.status) {
            case GpuTimingStatus::Ready:
                ++stats.ready;
                stats.totalNanoseconds += static_cast<long double>(sample.nanoseconds);
                stats.maxNanoseconds = std::max(stats.maxNanoseconds, sample.nanoseconds);
                break;
            case GpuTimingStatus::Pending: ++stats.pending; break;
            case GpuTimingStatus::Skipped: ++stats.skipped; break;
            case GpuTimingStatus::Unavailable: ++stats.unavailable; break;
        }
    }
    return stats;
}

const char* gpuTimingStatusName(GpuTimingStatus status) {
    switch (status) {
        case GpuTimingStatus::Pending: return "pending";
        case GpuTimingStatus::Ready: return "ready";
        case GpuTimingStatus::Skipped: return "skipped";
        case GpuTimingStatus::Unavailable: return "unavailable";
    }
    return "invalid";
}

bool writeGpuTimingCsv(std::ostream& output, const GpuTimingSession& session) {
    if (!validFinalGpuTiming(session)) return false;
    output << "sample,gpu_status,gpu_elapsed_ns\n";
    for (std::size_t i = 0; i < session.samples.size(); ++i) {
        const auto& sample = session.samples[i];
        output << i << ',' << gpuTimingStatusName(sample.status) << ',';
        if (sample.status == GpuTimingStatus::Ready) output << sample.nanoseconds;
        output << '\n';
    }
    return static_cast<bool>(output);
}