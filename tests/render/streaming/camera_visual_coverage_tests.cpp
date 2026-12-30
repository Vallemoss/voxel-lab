// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/VisualCoverage.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::camera_visual_coverage {
int run(){
 for(double x:{-65.,-32.,-.51,-.5,0.,15.49,15.5,24.,31.,32.,65.}) {
  auto window=visualColumnWindow({x,-80,0},4);assert(window&&window->size()==81);
  assert(x-(window->minX*16-.5)>=64);
  assert(window->maxX*16+15.5-x>=64);
  assert(window->contains({int(std::floor((x+.5)/16)),0}));
 }
 assert(!visualColumnWindow({0,0,0},5));
 assert(!visualColumnWindow({std::numeric_limits<double>::infinity(),0,0},4));
return 0;
}
const bool registered=test_harness::add("camera_visual_coverage",run);
}
