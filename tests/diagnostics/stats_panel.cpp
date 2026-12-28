// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/StatsPanel.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::stats_panel {
int run() {
    assert(statsPanelArea(0, 0).scale == 0);
    assert(statsPanelArea(320, 180, true).scale == 1);
    assert(statsPanelArea(960, 540, true).scale == 2);
    assert(statsPanelArea(1920, 1080, true).scale == 3);
    assert(statsPanelArea(3840, 2160, true).scale == 4);
    assert(statsPanelArea(160, 120).scale == 0);
    for (int width : {176, 320, 960, 1920, 3840}) {
        for (int height : {166, 180, 540, 1080, 2160}) {
            const auto area = statsPanelArea(width,height);
            assert(area.scale > 0 && area.x >= area.y);
            assert(width - area.x - area.scale*StatsPanel::width == area.y);
            assert(area.y + area.scale*StatsPanel::height < height/2);
        }
    }
    FrameStatistics stats{30, 0.5, 0.02, {}};
    const auto initial = makeStatsPanel({}, {});
    const auto active = makeStatsPanel(stats, {});
    assert(initial.pixels != active.pixels);
    stats.lastFrame.indicesSubmitted = 600;
    stats.lastFrame.drawCalls = 10;
    assert(makeStatsPanel(stats, {}).pixels != active.pixels);
    const auto away = makeStatsPanel(stats, {-12.5, 2.0, 25.0});
    assert(away.pixels != makeStatsPanel(stats, {}).pixels);
    const auto edge = makeStatsPanel(stats, {1e12, -1e12, std::numeric_limits<double>::quiet_NaN()});
    assert(edge.pixels != away.pixels);
    StreamingDiagnostics stream{32,12,16,81,225,2,7,3,true};
    const auto streamed=makeStatsPanel(stats,{},nullptr,&stream);assert(streamed.pixels!=active.pixels);
    stream.nativeReady=false;assert(makeStatsPanel(stats,{},nullptr,&stream).pixels!=streamed.pixels);
    stream.nativeColumns=stream.farPending=stream.jobs=stream.reused=stream.cancelled=std::numeric_limits<std::size_t>::max();
    const auto overflow=makeStatsPanel(stats,{},nullptr,&stream);assert(overflow.pixels!=streamed.pixels);
return 0;
}
const bool registered=test_harness::add("stats_panel",run);
}
