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
    const char* resume[]{"voxel","--resume","world.vlw","--normal-y","--hold-sprint"};
    auto cmd=parseBenchmarkArguments(5,resume);
    assert(cmd.valid&&cmd.resume&&cmd.normalY&&cmd.holdSprint&&cmd.loadWorld==cmd.saveWorld);
    for(const auto flag:{"--developer","--load","--save","--seed","--world","--resume"}){
        const char* invalid[]{"voxel","--resume","path",flag,"1"};
        assert(!parseBenchmarkArguments(flag==std::string_view("--developer")?4:5,invalid).valid);
    }
    const char* conflict[]{"voxel","--normal-y","--invert-y"};
    assert(!parseBenchmarkArguments(3,conflict).valid);
    return 0;
}
const bool registered=test_harness::add("session_options",run);
}
