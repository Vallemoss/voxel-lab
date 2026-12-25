// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Exploration.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

double explorationVelocity(int frame) {
    if (frame < 0 || frame >= ExplorationFrames) {
        return 0;
    }
    return frame < ExplorationLegFrames ? 3.0 : -3.0;
}
double explorationSurveyPosition(int frame) {
    if (frame < 0 || frame >= ExplorationFrames) return 0;
    const int step = frame < ExplorationLegFrames ? frame+1 : ExplorationFrames-frame-1;
    return step*0.05;
}
std::optional<IntervalSummary> summarizeIntervals(std::vector<double> seconds) {
    if (seconds.empty()) {
        return std::nullopt;
    }
    for (double v : seconds) {
        if (!std::isfinite(v) || v <= 0) {
            return std::nullopt;
        }
    }
    std::sort(seconds.begin(), seconds.end());
    const auto n = seconds.size();
    const double total = std::accumulate(seconds.begin(), seconds.end(), 0.0);
    if (!std::isfinite(total)) {
        return std::nullopt;
    }
    auto percentile = [&](double q) { return 1000 * seconds[static_cast<std::size_t>(std::ceil(q * n)) - 1]; };
    const auto slow = (n + 99) / 100;
    const double tail = std::accumulate(seconds.end() - slow, seconds.end(), 0.0);
    return IntervalSummary{n / total,       1000 * total / n,      percentile(.5), percentile(.95),
                           percentile(.99), 1000 * seconds.back(), slow / tail};
}

double ExplorationRoute::velocity(double x) {
    if (arrived) {
        return 0;
    }
    if (!returning && std::abs(x - 144.0) < 1e-7) {
        returning = true;
    }
    if (returning && std::abs(x) < 1e-7) {
        arrived = true;
        return 0;
    }
    return std::clamp(((returning ? 0.0 : 144.0) - x) / ExplorationStep, -3.0, 3.0);
}
