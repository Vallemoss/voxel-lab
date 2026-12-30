// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/materials/TextureQuality.hpp"
#include "diagnostics/Benchmark.hpp"
#include <cassert>
#include <string>
namespace voxel_tests::texture_quality {
int run(){
    for(const auto* name:{"low","medium","high"}){
        const char* argv[]{"voxel","--textures",name};
        const auto parsed=parseBenchmarkArguments(3,argv);
        assert(parsed.valid && parsed.textureQuality);
        assert(std::string(textureQualityName(*parsed.textureQuality))==name);
        assert(textureQualityAvailable(*parsed.textureQuality));
    }
    const char* bad[]{"voxel","--textures","invalid"};
    assert(!parseBenchmarkArguments(3,bad).valid);
    const char* duplicate[]{"voxel","--textures","high","--textures","low"};
    assert(!parseBenchmarkArguments(5,duplicate).valid);
    const char* bench[]{"voxel","--benchmark","overview","--textures","high"};
    assert(!parseBenchmarkArguments(5,bench).valid);
    assert(!textureQualityAvailable(TextureQuality::Low,AssetDensity::Character));
    assert(!textureQualityAvailable(static_cast<TextureQuality>(99)));
return 0;
}
const bool registered=test_harness::add("texture_quality",run);
}
