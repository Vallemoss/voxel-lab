// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/Performance.hpp"
#include <cassert>
namespace voxel_tests::streaming_pending_label {
int run(){
 FrameStatistics stats;stats.sampleCount=60;stats.elapsedSeconds=1;stats.lastFrame.viewDistanceChunks=12;stats.lastFrame.horizonPending=7;
 auto title=formatPerformanceTitle(stats);assert(title.find("far pending 7")!=std::string::npos);
return 0;
}
const bool registered=test_harness::add("streaming_pending_label",run);
}
