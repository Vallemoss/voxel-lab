// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainStream.hpp"
#include "diagnostics/Benchmark.hpp"
#include <cassert>
#include <vector>
namespace voxel_tests::hollows {
int run() {
    const char* args[]{"voxel","--world","hollows"};
    const auto command = parseBenchmarkArguments(3,args);
    assert(command.valid && command.world == TerrainProfile::Hollows);
    const auto settings = terrainPreset(TerrainProfile::Hollows,1337);
    TerrainStream stream(settings);
    PlayerBody player;
    assert(resetTerrainStream(stream,player) == StreamStatus::Updated);
    auto& world = stream.regions.active;
    assert(terrainBodyFits(world,player));
    int holes = 0, canopy = 0, differences = 0;
    for (int z=-32; z<32; ++z) for (int x=-32; x<32; ++x) {
        int h=0;
        assert(sampleTerrainHeight(settings,x,z,h));
        bool empty = false;
        for (int y=0; y<=h; ++y) {
            BlockType direct{}, other{};
            assert(sampleTerrainBlock(settings,{x,y,z},direct));
            assert(direct == getBlock(world,x,y,z));
            const auto alternate = terrainPreset(TerrainProfile::Hollows,42);
            other = terrainLayer(alternate,{x,y,z},h);
            differences += other != direct;
            if (y < 3 || (x>=-3 && x<=3 && z>=-3 && z<=3)) assert(direct != BlockType::Air);
            if (direct == BlockType::Air) empty = true;
            else if (empty) ++canopy;
        }
        holes += getBlock(world,x,h,z) == BlockType::Air;
    }
    assert(holes > 0 && canopy > 0 && differences > 0);

    // Flood from above through two-cell clearances. This checks connectivity, not jump limits.
    std::vector<GridPosition> open{{0,31,0}};
    std::vector<bool> seen(64*64*32);
    constexpr GridPosition neighbors[]{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    bool underground = false;
    for (std::size_t i=0; i<open.size() && !underground; ++i) {
        const auto [x,y,z] = open[i];
        if (getBlock(world,x,y+2,z) != BlockType::Air) underground = true;
        for (auto offset : neighbors) {
            int a=x+offset.x, b=y+offset.y, c=z+offset.z;
            if (a < -32 || a >= 32 || b < 3 || b > 31 || c < -32 || c >= 32) continue;
            const auto index = (b*64+c+32)*64+a+32;
            if (seen[index]) continue;
            seen[index] = true;
            if (getBlock(world,a,b,c)==BlockType::Air && getBlock(world,a,b+1,c)==BlockType::Air)
                open.push_back({a,b,c});
        }
    }
    assert(underground);
    for (auto seed : {0u,1u,27u,0xffffffffu}) {
        TerrainStream check(terrainPreset(TerrainProfile::Hollows,seed));
        assert(resetTerrainStream(check,player) == StreamStatus::Updated);
        assert(terrainBodyFits(check.regions.active,player));
    }
return 0;
}
const bool registered=test_harness::add("hollows",run);
}
