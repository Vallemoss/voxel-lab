// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/Benchmark.hpp"
#include <array>
#include <cassert>
#include <initializer_list>
#include <vector>
namespace voxel_tests::texture_arguments {
BenchmarkCommand parse(std::initializer_list<const char*> arguments) {
    const std::vector<const char*> values(arguments);
    return parseBenchmarkArguments(static_cast<int>(values.size()), values.data());
}

int run() {
    const std::array<const char*,3> names{"low", "medium", "high"};
    for (const char* option : {"--texture-quality", "--textures"}) {
        for (unsigned i=0; i<names.size(); ++i) {
            const auto command = parse({"voxel.exe", "--world", "natural", option, names[i]});
            assert(command.valid && !command.enabled);
            assert(command.world == TerrainProfile::Natural);
            assert(command.textureQuality == TextureQuality(i));
        }
        assert(!parse({"voxel.exe", option}).valid);
        assert(!parse({"voxel.exe", option, nullptr}).valid);
        assert(!parse({"voxel.exe", option, "ultra"}).valid);
        assert(!parse({"voxel.exe", option, "low", option, "high"}).valid);
        assert(!parse({"voxel.exe", "--benchmark", "overview", option, "low"}).valid);
    }
    assert(!parse({"voxel.exe", "--texture-quality", "low", "--textures", "high"}).valid);
    assert(!parse({"voxel.exe", "--textures", "low", "--texture-quality", "high"}).valid);
    assert(parse({"voxel.exe", "--world", "plains-v2", "--texture-quality", "medium"}).valid);
    assert(parse({"voxel.exe", "--world", "highlands-v2", "--texture-quality", "high"}).valid);
    assert(parse({"voxel.exe"}).valid && !parse({"voxel.exe"}).textureQuality);
return 0;
}
const bool registered=test_harness::add("texture_arguments",run);
}
