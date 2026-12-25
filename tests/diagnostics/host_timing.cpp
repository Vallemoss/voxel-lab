// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/Benchmark.hpp"
#include "diagnostics/GpuTiming.hpp"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
namespace voxel_tests::host_timing {
#ifdef NDEBUG
#error "Host timing tests require active assertions"
#endif

namespace {
RenderCounters counts() {return {1664,193,20736,4,64,64,0};}
bool near(double a,double b) {return std::abs(a-b)<1e-12;}
std::string read(const std::filesystem::path& path) {
    std::ifstream input(path);assert(input);return {std::istreambuf_iterator<char>(input),{}};
}
BenchmarkCommand parse(std::initializer_list<const char*> args) {
    const std::vector<const char*> values(args);
    return parseBenchmarkArguments(static_cast<int>(values.size()),values.data());
}
void arguments() {
    assert(!parse({"voxel.exe"}).hostTimingEnabled);
    assert(!parse({"voxel.exe","--benchmark","away"}).hostTimingEnabled);
    assert(!parse({"voxel.exe","--host-timing"}).valid);
    assert(!parse({"voxel.exe","--host-timing","--host-timing","--benchmark","away"}).valid);
    assert(!parse({"voxel.exe","--help","--host-timing"}).valid);
    const auto both=parse({"voxel.exe","--host-timing","--benchmark","overview","--gpu-timing","--no-vsync","--no-frustum"});
    assert(both.valid && both.hostTimingEnabled && both.gpuTimingEnabled && both.swapInterval==0 && !both.frustumCullingEnabled);
    const auto host=parse({"voxel.exe","--benchmark","away","--benchmark-scene","islands64","--host-timing"});
    assert(host.valid && host.hostTimingEnabled && !host.gpuTimingEnabled && host.workload==BenchmarkScene::Islands64);
}
void acceptedFrames() {
    BenchmarkSession session;assert(beginBenchmark(session,{0.2,0.3,8},true));
    const auto capacity=session.samples.capacity();
    assert(recordBenchmarkInterval(session,0.1,counts(),0.05));
    assert(recordBenchmarkInterval(session,0.2,counts(),0.04));
    assert(session.phase==BenchmarkPhase::Capturing && session.samples.empty());
    assert(recordBenchmarkInterval(session,0.1,counts(),0.0));
    assert(recordBenchmarkInterval(session,0.2,counts(),0.004));
    assert(session.phase==BenchmarkPhase::Completed && session.samples.size()==2);
    assert(session.samples.capacity()==capacity && session.samples[0].hostDrawSeconds.has_value());
    assert(*session.samples[0].hostDrawSeconds==0.0 && near(*session.samples[1].hostDrawSeconds,0.004));
    assert(!recordBenchmarkInterval(session,1.0,counts(),0.03) && session.samples.size()==2);
    const auto oldCount=session.samples.size();
    assert(!beginBenchmark(session,{-1,1,8},false));
    assert(session.hostTimingEnabled && session.samples.size()==oldCount);
    assert(beginBenchmark(session,{0,1,8}));
    assert(!session.hostTimingEnabled && recordBenchmarkInterval(session,0.2,counts()));
    assert(!session.samples.front().hostDrawSeconds.has_value());
}
void rejectInvalidSamples() {
    BenchmarkSession session;
    for (double value:{-0.01,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::max()}) {
        assert(beginBenchmark(session,{0,1,8},true));
        assert(!recordBenchmarkInterval(session,0.1,counts(),value));
        assert(session.reason==BenchmarkAbort::InvalidHostTiming && session.samples.empty());
    }
    assert(beginBenchmark(session,{0,1,8},true));
    assert(!recordBenchmarkInterval(session,0.1,counts()));
    assert(session.reason==BenchmarkAbort::InvalidHostTiming);
    assert(beginBenchmark(session,{0,1,8},false));
    assert(!recordBenchmarkInterval(session,0.1,counts(),0.0));
    assert(session.reason==BenchmarkAbort::InvalidHostTiming);
    assert(beginBenchmark(session,{0.2,1,8},true));
    assert(!recordBenchmarkInterval(session,0.1,counts(),-0.1));
    assert(session.reason==BenchmarkAbort::InvalidHostTiming && session.warmedSeconds==0.0);
    assert(beginBenchmark(session,{0,1,8},true));
    assert(!recordBenchmarkInterval(session,0.0,counts(),0.0));
    assert(session.reason==BenchmarkAbort::InvalidInterval);
    assert(beginBenchmark(session,{0,1,8},true));
    assert(recordBenchmarkInterval(session,0.1,counts(),0.002));
    auto changed=counts();++changed.drawCalls;
    assert(!recordBenchmarkInterval(session,0.1,changed,0.003));
    assert(session.reason==BenchmarkAbort::CountersChanged && session.samples.size()==1);
    abortBenchmark(session,BenchmarkAbort::WindowClosed);assert(session.samples.size()==1);
}
void exportFiles() {
    const auto root=std::filesystem::current_path()/"host-timing-test-output";
    std::vector<std::filesystem::path> created;
    BenchmarkSession session;assert(beginBenchmark(session,{0,0.3,8},true));
    assert(recordBenchmarkInterval(session,0.1,counts(),0.0));
    assert(recordBenchmarkInterval(session,0.2,counts(),0.004));
    std::string error;std::filesystem::path timed;
    assert(saveBenchmark(root,BenchmarkCase::Overview,session,{},timed,error));created.push_back(timed);
    assert(read(timed/"host_samples.csv")=="sample,host_draw_seconds\n0,0\n1,0.0040000000000000001\n");
    auto summary=read(timed/"summary.txt");
    assert(summary.starts_with("format_version=4\nstatus=completed\n"));
    assert(summary.find("host_timing=on\n")!=std::string::npos);
    assert(summary.find("host_samples=2\nhost_mean_ms=2\nhost_max_ms=4\n")!=std::string::npos);
    assert(!std::filesystem::exists(timed/"host_samples.csv.tmp"));
    assert(!std::filesystem::exists(timed/"gpu_samples.csv"));
    const auto original=read(timed/"host_samples.csv");
    std::filesystem::path again;assert(saveBenchmark(root,BenchmarkCase::Overview,session,{},again,error));created.push_back(again);
    assert(again!=timed && read(timed/"host_samples.csv")==original);

    GpuTimingSession gpu;assert(beginGpuTiming(gpu,8));
    assert(appendGpuTimingSample(gpu,true) && recordGpuTimingResult(gpu,0,1234));
    assert(appendGpuTimingSample(gpu,false));finalizeGpuTiming(gpu);
    std::filesystem::path both;assert(saveBenchmark(root,BenchmarkCase::Overview,session,{},both,error,&gpu));created.push_back(both);
    assert(read(both/"host_samples.csv")==original);
    assert(read(both/"gpu_samples.csv")=="sample,gpu_status,gpu_elapsed_ns\n0,ready,1234\n1,skipped,\n");
    assert(read(both/"summary.txt").find("and host timestamp calls; excludes swap\n")!=std::string::npos);

    const auto rejected=root/"rejected";std::filesystem::path unchanged="unchanged";
    auto invalid=session;invalid.samples[0].hostDrawSeconds.reset();
    assert(!saveBenchmark(rejected,BenchmarkCase::Overview,invalid,{},unchanged,error));
    assert(unchanged=="unchanged" && !std::filesystem::exists(rejected));
    invalid=session;invalid.samples[0].hostDrawSeconds=-1;
    assert(!saveBenchmark(rejected,BenchmarkCase::Overview,invalid,{},unchanged,error));
    invalid=session;invalid.hostTimingEnabled=false;
    assert(!saveBenchmark(rejected,BenchmarkCase::Overview,invalid,{},unchanged,error));
    for (const auto* key:{"host_timing","host_timing_scope","host_samples","host_mean_ms","host_max_ms"})
        assert(!saveBenchmark(rejected,BenchmarkCase::Overview,session,{{key,"forged"}},unchanged,error));
    assert(!std::filesystem::exists(rejected));

    BenchmarkSession off;assert(beginBenchmark(off,{0,0.1,8}));assert(recordBenchmarkInterval(off,0.1,counts()));
    std::filesystem::path disabled;assert(saveBenchmark(root,BenchmarkCase::Overview,off,{},disabled,error));created.push_back(disabled);
    assert(!std::filesystem::exists(disabled/"host_samples.csv"));
    summary=read(disabled/"summary.txt");
    assert(summary.find("host_timing=off\nhost_timing_scope=not_requested\nhost_samples=0\nhost_mean_ms=unavailable\nhost_max_ms=unavailable\n")!=std::string::npos);
    assert(read(disabled/"frames.csv").starts_with("sample,frame_seconds,blocks,draws,triangles,line_vertices,meshes_considered,meshes_submitted,meshes_culled\n"));

    BenchmarkSession empty;assert(beginBenchmark(empty,{0,1,8},true));abortBenchmark(empty,BenchmarkAbort::FocusLost);
    std::filesystem::path aborted;assert(saveBenchmark(root,BenchmarkCase::Away,empty,{},aborted,error));created.push_back(aborted);
    assert(read(aborted/"host_samples.csv")=="sample,host_draw_seconds\n");
    assert(read(aborted/"summary.txt").find("host_samples=0\nhost_mean_ms=unavailable\nhost_max_ms=unavailable\n")!=std::string::npos);

    // Remove only files and empty directories created by this test.
    for (const auto& directory:created) {
        for (const auto* name:{"frames.csv","summary.txt","host_samples.csv","gpu_samples.csv"})
            if (std::filesystem::exists(directory/name))assert(std::filesystem::remove(directory/name));
        assert(std::filesystem::remove(directory));
    }
}
} // namespace

int run() {
    arguments();acceptedFrames();rejectInvalidSamples();exportFiles();
    std::cout<<"Host timing tests passed; optional zero/missing data, accepted-frame association, bounded capture and version-4 export"<<'\n';
return 0;
}
const bool registered=test_harness::add("host_timing",run);
}
