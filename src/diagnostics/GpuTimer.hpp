// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_GPU_TIMER_HPP
#define VOXEL_LAB_GPU_TIMER_HPP

#include <glad/gl.h>
#include "GpuTiming.hpp"
#include <array>
#include <chrono>
#include <limits>

constexpr std::size_t GpuTimerSlotCount = 8;
constexpr std::size_t GpuTimerNoSample = std::numeric_limits<std::size_t>::max();
constexpr double GpuTimerDrainSeconds = 0.25;
struct GpuTimerSlot {
    GLuint query = 0;
    bool pending = false;
    std::size_t sample = GpuTimerNoSample;
    std::chrono::steady_clock::time_point issued;
};

// Owns query names. Its scope must end while the originating context is current.
struct GpuTimer {
    std::array<GpuTimerSlot, GpuTimerSlotCount> slots{};
    int activeSlot = -1;
    GLint counterBits = 0;
    GpuTimer() = default;
    GpuTimer(const GpuTimer&) = delete;
    GpuTimer& operator=(const GpuTimer&) = delete;
    ~GpuTimer();
};
enum class GpuTimerIssue { Issued, Busy, Error };
bool initializeGpuTimer(GpuTimer& timer);
GpuTimerIssue beginGpuFrame(GpuTimer& timer);
int endGpuFrame(GpuTimer& timer);
bool associateGpuSample(GpuTimer& timer, int ticket, std::size_t sample);
bool collectGpuTimes(GpuTimer& timer, GpuTimingSession& timing);
bool pendingGpuSamples(const GpuTimer& timer);

#endif