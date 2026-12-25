// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainStream.hpp"
#include "diagnostics/Benchmark.hpp"
#include <algorithm>
#include <cassert>
#include <limits>
namespace voxel_tests::uplands {
namespace {
int height(const TerrainSettings& s, int x, int z) {
    int y = -1;
    assert(sampleTerrainHeight(s,x,z,y));
    return y;
}
BenchmarkCommand parse(std::initializer_list<const char*> args) {
    return parseBenchmarkArguments(static_cast<int>(args.size()),args.begin());
}
}

int run() {
    const auto input = parse({"voxel","--world","uplands","--seed","4294967295"});
    assert(input.valid && input.seed == 0xffffffffu && input.world == TerrainProfile::Uplands);
    assert(parse({"voxel","--seed","0"}).seed == 0);
    for (const auto* value : {"", "-1", "4z", "4294967296"})
        assert(!parse({"voxel","--seed",value}).valid);
    assert(!parse({"voxel","--seed","1","--seed","2"}).valid);
    assert(!parse({"voxel","--world","uplands","--benchmark","away"}).valid);
    assert(!parse({"voxel","--world","bad"}).valid);
    const auto s = terrainPreset(TerrainProfile::Uplands,1337);
    int low = 31, high = 0, different = 0;
    for (int z = -64; z < 64; ++z) for (int x = -64; x < 64; ++x) {
        const int y = height(s,x,z);
        assert(y >= s.minimumSurfaceY && y <= s.maximumSurfaceY);
        low = std::min(low,y);
        high = std::max(high,y);
        different += height(terrainPreset(s.profile,42),x,z) != y;
    }
    assert(high-low >= 8 && different > 8192);
    for (int x : {std::numeric_limits<int>::min(),-33,-32,-1,0,31,32,std::numeric_limits<int>::max()})
        for (int z : {-33,-1,0,32}) {
            const auto addr = splitBlockPosition({x,height(s,x,z),z});
            Chunk chunk;
            assert(sampleTerrainChunk(s,addr.chunk,chunk) == TerrainChunkStatus::Ready);
            assert(getChunkBlock(chunk,addr.local.x,addr.local.y,addr.local.z) == BlockType::Grass);
        }
    TerrainStream stream(s);
    PlayerBody player;
    assert(resetTerrainStream(stream,player) == StreamStatus::Updated);
    assert(terrainBodyFits(stream.regions.active,player));
    assert(player.feet[1] == height(s,0,0)+0.5);
return 0;
}
const bool registered=test_harness::add("uplands",run);
}
