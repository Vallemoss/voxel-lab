// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/LiveWorkBudget.hpp"
#include <cassert>
#include <limits>
namespace {int run(){
 auto free=liveWorkBudget(1,false),busy=liveWorkBudget(1,true),late=liveWorkBudget(4,false);
 assert(free.nativeSlices==8&&free.horizonJobs==2);
 assert(busy.nativeSlices==2&&busy.horizonJobs==1&&late.horizonJobs==1);
 for(double t:{-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){
  auto b=liveWorkBudget(t,false);assert(b.nativeSlices>0&&b.nativeSlices<=8&&b.horizonJobs==1);
 }
 return 0;
}const bool registered=test_harness::add("live_work_admission_retains_progress",run);}
