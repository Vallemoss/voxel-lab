// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/DebugView.hpp"
#include "diagnostics/StatsPanel.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::debug_view {
int run(){
 auto d=inspectDebugView({-0.6,-16.6,32},{1,0,0},0);assert(d.valid&&d.block.x==-1&&d.chunk.x==-1&&d.local.x==15&&d.region.x==-1&&d.facing=="EAST");
 assert(inspectDebugView({0,0,0},{0,0,-1},0).facing=="NORTH");
 assert(!inspectDebugView({std::numeric_limits<double>::infinity(),0,0},{0,0,-1},0).valid);
 assert(makeChunkBorderLines({0,-2,0},16).size()==150);assert(makeChunkBorderLines({},32).size()==54);assert(makeChunkBorderLines({},3).empty());
 FrameStatistics s{1,1,1,{}};assert(makeStatsPanel(s,{}).pixels!=makeStatsPanel(s,{},&d).pixels);
return 0;
}
const bool registered=test_harness::add("debug_view",run);
}
