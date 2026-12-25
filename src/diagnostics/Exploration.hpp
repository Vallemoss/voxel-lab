// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_EXPLORATION_HPP
#define VOXEL_LAB_EXPLORATION_HPP
#include <optional>
#include <vector>

inline constexpr int ExplorationLegFrames = 2880;
inline constexpr int ExplorationFrames = 2 * ExplorationLegFrames;
inline constexpr double ExplorationStep = 1.0 / 60.0;
// Constant-speed route, 96 simulated seconds, independent of presentation cadence.
double explorationVelocity(int frame);

// Survey camera follows a fixed diagonal above the maximum terrain envelope.
double explorationSurveyPosition(int frame);

// Hills route follows physical X, so collision delays do not shorten the excursion.
struct ExplorationRoute {
    bool returning = false;
    bool arrived = false;
    double velocity(double x);
};
inline constexpr int ExplorationHillsFrameLimit = 12000;

struct IntervalSummary {
    double fps = 0, meanMs = 0, p50Ms = 0, p95Ms = 0, p99Ms = 0, maxMs = 0, low1Fps = 0;
};
// Nearest-rank percentiles and reciprocal mean of the slowest ceil(1%) intervals.
std::optional<IntervalSummary> summarizeIntervals(std::vector<double> seconds);
#endif
