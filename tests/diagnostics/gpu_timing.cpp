// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/GpuTiming.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
namespace voxel_tests::gpu_timing {
#ifdef NDEBUG
#error "GPU timing data tests require active assertions"
#endif

int run() {
    GpuTimingSession session;
    assert(!beginGpuTiming(session,0) && !beginGpuTiming(session,GpuTimingHardSampleLimit+1));
    assert(beginGpuTiming(session,5));const auto capacity=session.samples.capacity();
    for(bool issued:{true,false,true,true,true})assert(appendGpuTimingSample(session,issued));
    assert(!appendGpuTimingSample(session,true)&&session.samples.capacity()==capacity);
    assert(!recordGpuTimingResult(session,99,1)&&!recordGpuTimingResult(session,1,1));
    // Results arrive later/out of order; a real zero stays distinguishable from missing.
    assert(recordGpuTimingResult(session,2,0));
    assert(recordGpuTimingResult(session,0,2000000));
    assert(!recordGpuTimingResult(session,0,5));
    assert(markGpuTimingUnavailable(session,3)&&!recordGpuTimingResult(session,3,4));
    assert(!validFinalGpuTiming(session));
    std::ostringstream premature;assert(!writeGpuTimingCsv(premature,session)&&premature.str().empty());
    finalizeGpuTiming(session);finalizeGpuTiming(session);
    assert(validFinalGpuTiming(session)&&session.samples[4].status==GpuTimingStatus::Unavailable);
    assert(!recordGpuTimingResult(session,4,5)&&!markGpuTimingUnavailable(session,4)&&!appendGpuTimingSample(session,true));
    const auto stats=gpuTimingStatistics(session);
    assert(stats.ready==2&&stats.skipped==1&&stats.unavailable==2&&stats.pending==0);
    assert(stats.totalNanoseconds==2000000.0L&&stats.maxNanoseconds==2000000);
    std::ostringstream csv;assert(writeGpuTimingCsv(csv,session));
    assert(csv.str()=="sample,gpu_status,gpu_elapsed_ns\n0,ready,2000000\n1,skipped,\n2,ready,0\n3,unavailable,\n4,unavailable,\n");
    const auto preserved=csv.str();assert(!beginGpuTiming(session,0)&&session.samples.size()==5);
    session.samples[1].nanoseconds=9;assert(!validFinalGpuTiming(session));session.samples[1].nanoseconds=0;
    session.samples[1].status=static_cast<GpuTimingStatus>(99);assert(!validFinalGpuTiming(session));
    assert(beginGpuTiming(session,2));
    for(int i=0;i<2;++i){assert(appendGpuTimingSample(session,true));assert(recordGpuTimingResult(session,i,std::numeric_limits<std::uint64_t>::max()));}
    finalizeGpuTiming(session);const auto large=gpuTimingStatistics(session);
    assert(std::isfinite(large.totalNanoseconds)&&large.totalNanoseconds>static_cast<long double>(large.maxNanoseconds));
    assert(gpuCounterLatencySafe(30,0.1)&&!gpuCounterLatencySafe(30,2.0));
    assert(gpuCounterLatencySafe(64,1000)&&!gpuCounterLatencySafe(0,0)&&!gpuCounterLatencySafe(65,0));
    assert(!gpuCounterLatencySafe(32,-1)&&!gpuCounterLatencySafe(32,std::numeric_limits<double>::infinity()));
    assert(!gpuCounterLatencySafe(32,std::numeric_limits<double>::quiet_NaN()));
    assert(!gpuCounterLatencySafe(30,std::ldexp(1.0,30)/1000000000.0));
    assert(!preserved.empty());
    std::cout<<"GPU timing data tests passed; delayed association, missing/zero distinction, bounded storage, counter range and final CSV"<<'\n';
return 0;
}
const bool registered=test_harness::add("gpu_timing",run);
}
