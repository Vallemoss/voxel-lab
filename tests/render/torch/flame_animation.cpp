// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/torch/FlameAnimation.hpp"
#include <cassert>
#include <limits>
namespace {int animationTest(){
 for(unsigned i=0;i<8;++i)assert(torchFlameFrame((i+.25)/12)==i);
 assert(torchFlameFrame(8.25/12)==0);assert(torchFlameFrame(-1)==0);
 assert(torchFlameFrame(std::numeric_limits<double>::quiet_NaN())==0);
 for(int rate:{30,60,144})for(int i=0;i<rate;++i)assert(torchFlameFrame(double(i)/rate)<8);
 return 0;}const bool reg=test_harness::add("flame_time_based_loop",animationTest);}
