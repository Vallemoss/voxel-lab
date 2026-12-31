// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "diagnostics/Benchmark.hpp"
namespace {
int run(){
const char* a[]{"voxel","--toggle-sprint","--invert-y"};
    auto settings=parseBenchmarkArguments(3,a);
    assert(settings.valid && settings.toggleSprint && settings.invertY && !settings.developer);
    const char* d[]{"voxel","--developer","--save","foo.vlw"};
    assert(parseBenchmarkArguments(2,d).developer && !parseBenchmarkArguments(4,d).valid);
    const char* bad[]{"voxel","--developer","--developer"};
    assert(!parseBenchmarkArguments(3,bad).valid);
    return 0;
}
const bool registered=test_harness::add("session_options",run);
}
