// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "GpuTimer.hpp"

GpuTimer::~GpuTimer() {
    if (activeSlot >= 0) glEndQuery(GL_TIME_ELAPSED);
    for (const auto& slot : slots) if (slot.query != 0) glDeleteQueries(1, &slot.query);
}

bool initializeGpuTimer(GpuTimer& timer) {
    if (timer.counterBits != 0 || timer.activeSlot != -1) return false;
    for (const auto& slot : timer.slots) if (slot.query != 0 || slot.pending) return false;
    if (glGetError() != GL_NO_ERROR) return false;
    GLint current = 0, bits = 0;
    glGetQueryiv(GL_TIME_ELAPSED, GL_CURRENT_QUERY, &current);
    glGetQueryiv(GL_TIME_ELAPSED, GL_QUERY_COUNTER_BITS, &bits);
    if (glGetError() != GL_NO_ERROR || current != 0 || bits <= 0 || bits > 64) return false;
    for (auto& slot : timer.slots) {
        glGenQueries(1, &slot.query);
        if (slot.query == 0 || glGetError() != GL_NO_ERROR) return false;
    }
    timer.counterBits = bits;
    return true;
}

GpuTimerIssue beginGpuFrame(GpuTimer& timer) {
    if (timer.counterBits <= 0 || timer.activeSlot != -1) return GpuTimerIssue::Error;
    for (std::size_t i = 0; i < timer.slots.size(); ++i) {
        auto& slot = timer.slots[i];
        if (slot.pending) continue;
        if (slot.query == 0) return GpuTimerIssue::Error;
        slot.sample = GpuTimerNoSample;
        slot.issued = std::chrono::steady_clock::now();
        glBeginQuery(GL_TIME_ELAPSED, slot.query);
        timer.activeSlot = static_cast<int>(i);
        return GpuTimerIssue::Issued;
    }
    return GpuTimerIssue::Busy;
}

int endGpuFrame(GpuTimer& timer) {
    const int ticket = timer.activeSlot;
    if (ticket < 0 || static_cast<std::size_t>(ticket) >= timer.slots.size()) return -1;
    glEndQuery(GL_TIME_ELAPSED);
    timer.slots[ticket].pending = true;
    timer.activeSlot = -1;
    return ticket;
}

bool associateGpuSample(GpuTimer& timer, int ticket, std::size_t sample) {
    if (ticket < 0 || static_cast<std::size_t>(ticket) >= timer.slots.size() || sample == GpuTimerNoSample) return false;
    auto& slot = timer.slots[ticket];
    if (!slot.pending || slot.sample != GpuTimerNoSample) return false;
    slot.sample = sample;
    return true;
}

bool collectGpuTimes(GpuTimer& timer, GpuTimingSession& timing) {
    if (timer.activeSlot != -1) return false;
    for (auto& slot : timer.slots) {
        if (!slot.pending) continue;
        GLuint available = GL_FALSE;
        glGetQueryObjectuiv(slot.query, GL_QUERY_RESULT_AVAILABLE, &available);
        if (available != GL_TRUE) continue;
        GLuint64 nanoseconds = 0;
        glGetQueryObjectui64v(slot.query, GL_QUERY_RESULT, &nanoseconds);
        const auto sample = slot.sample;
        slot.pending = false;
        slot.sample = GpuTimerNoSample;
        // Warmup, baseline and rejected frames deliberately have no retained sample.
        if (sample != GpuTimerNoSample) {
            const double latency = std::chrono::duration<double>(std::chrono::steady_clock::now() - slot.issued).count();
            const bool safe = gpuCounterLatencySafe(timer.counterBits, latency);
            if (safe ? !recordGpuTimingResult(timing, sample, nanoseconds) : !markGpuTimingUnavailable(timing, sample)) return false;
        }
    }
    return true;
}

bool pendingGpuSamples(const GpuTimer& timer) {
    for (const auto& slot : timer.slots)
        if (slot.pending && slot.sample != GpuTimerNoSample) return true;
    return false;
}