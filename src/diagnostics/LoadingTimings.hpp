// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_LOADING_TIMINGS_HPP
#define VOXEL_LAB_LOADING_TIMINGS_HPP
#include <chrono>
#include <cstddef>

// Generation is nested inside terrainStep. The other loading spans are disjoint.
struct LoadingTimings {
    double terrainStep = 0, generation = 0, meshBuild = 0, upload = 0, publication = 0;
    std::size_t rebuilt = 0, uploaded = 0, uploadBytes = 0;
    std::size_t airChunks = 0, visitedKeys = 0;
};

class ScopedHostTime {
    using Clock = std::chrono::steady_clock;
    double *output;
    Clock::time_point start;

  public:
    explicit ScopedHostTime(double *destination)
        : output(destination), start(destination ? Clock::now() : Clock::time_point{}) {}
    ~ScopedHostTime() {
        if (output) {
            *output += std::chrono::duration<double>(Clock::now() - start).count();
        }
    }
    ScopedHostTime(const ScopedHostTime &) = delete;
    ScopedHostTime &operator=(const ScopedHostTime &) = delete;
};
#endif
