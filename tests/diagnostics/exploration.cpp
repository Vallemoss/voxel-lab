// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/Exploration.hpp"
#include <cassert>
#include <cmath>
#include <limits>
namespace voxel_tests::exploration {
#ifdef NDEBUG
#error "Exploration tests require assertions"
#endif
int run() {
    assert(!summarizeIntervals({}));
    assert(!summarizeIntervals({0}));
    assert(!summarizeIntervals({-1}));
    assert(!summarizeIntervals({std::numeric_limits<double>::quiet_NaN()}));
    assert(!summarizeIntervals({std::numeric_limits<double>::infinity()}));
    const auto one = summarizeIntervals({.02});
    assert(one && one->fps == 50 && one->low1Fps == 50);
    const auto pair = summarizeIntervals({.03, .01});
    assert(pair && pair->p50Ms == 10 && pair->p99Ms == 30 && pair->maxMs == 30);
    std::vector<double> data(100, .01);
    data.back() = .1;
    const auto s = summarizeIntervals(data);
    assert(s && s->p99Ms == 10 && s->maxMs == 100 && s->low1Fps == 10);
    data.push_back(.2);
    const auto t = summarizeIntervals(data);
    assert(t && std::abs(t->low1Fps - 2 / .3) < 1e-10);
    double distance = 0;
    for (int f = 0; f < ExplorationFrames; ++f) {
        distance += explorationVelocity(f) * ExplorationStep;
        if (f == ExplorationLegFrames - 1) {
            assert(std::abs(distance - 144) < 1e-8);
        }
    }
    assert(std::abs(distance) < 1e-8);
    ExplorationRoute route;
    assert(route.velocity(0) == 3 && !route.returning);
    assert(std::abs(route.velocity(143.99) - .6) < 1e-9);
    assert(route.velocity(144) == -3 && route.returning);
    assert(route.velocity(0) == 0 && route.arrived);
    assert(route.velocity(100) == 0);
    assert(explorationVelocity(-1) == 0 && explorationVelocity(ExplorationFrames) == 0);
return 0;
}
const bool registered=test_harness::add("exploration",run);
}
