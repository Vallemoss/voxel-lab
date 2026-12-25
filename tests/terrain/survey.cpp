// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainStream.hpp"
#include "diagnostics/Exploration.hpp"
#include <cassert>
#include <cmath>
namespace voxel_tests::survey {
int run() {
    assert(explorationSurveyPosition(-1)==0 && explorationSurveyPosition(ExplorationFrames)==0);
    assert(explorationSurveyPosition(2879)==144 && explorationSurveyPosition(5759)==0);
    for (int f=0; f<5760; ++f) {
        const double x=explorationSurveyPosition(f);
        assert(x>=0 && x<=144);
        assert(std::abs(x-explorationSurveyPosition(5758-f))<0.051);
    }
    TerrainStream stream(terrainPreset(TerrainProfile::Hollows,1337));
    PlayerBody player;
    assert(resetTerrainStream(stream,player)==StreamStatus::Updated);
    assert(setBlock(stream.regions.active,0,0,3,BlockType::Air));
    assert(setBlock(stream.regions.active,0,30,3,BlockType::Stone));
    int changes=0;
    for (int f=0; f<5760; ++f) {
        double x=explorationSurveyPosition(f);
        player.feet={x,34,x};
        const auto result=followTerrainPlayer(stream,player);
        assert(result==StreamStatus::Stable || result==StreamStatus::Updated);
        changes+= result==StreamStatus::Updated;
        // The GPU integration consumes these keys after publication. This CPU test models that drain.
        assert(stream.regions.active.changes.chunks.size() <= TerrainRegionPendingChunkLimit);
        stream.regions.active.changes.chunks.clear();
        assert(stream.center.x==stream.center.z);
        assert(terrainBodyFits(stream.regions.active,player));
        assert(stream.regions.inactive.size()<=TerrainInactiveRegionLimit);
    }
    assert(changes==8 && stream.center.x==0);
    assert(getBlock(stream.regions.active,0,0,3)==BlockType::Air);
    assert(getBlock(stream.regions.active,0,30,3)==BlockType::Stone);
return 0;
}
const bool registered=test_harness::add("survey",run);
}
