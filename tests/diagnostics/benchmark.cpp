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
namespace voxel_tests::benchmark {
#ifdef NDEBUG
#error "Benchmark tests require active assertions"
#endif

namespace {
bool near(double a,double b) {return std::abs(a-b)<1e-12;}
BenchmarkCommand parse(std::initializer_list<const char*> args) {
    std::vector<const char*> values(args);return parseBenchmarkArguments(static_cast<int>(values.size()),values.data());
}
RenderCounters counts(){return {1055,13,13620,4,4,4,0};}
std::string read(const std::filesystem::path& file) {
    std::ifstream in(file);assert(in);return {std::istreambuf_iterator<char>(in),{}};
}
void arguments() {
    assert(parse({"voxel.exe"}).valid&&!parse({"voxel.exe"}).enabled);
    assert(parse({"voxel.exe","--help"}).help);
    assert(parse({"voxel.exe"}).frustumCullingEnabled);
    assert(parse({"voxel.exe","--no-frustum"}).valid && !parse({"voxel.exe","--no-frustum"}).frustumCullingEnabled);
    assert(!parse({"voxel.exe","--no-frustum","--no-frustum"}).valid);
    assert(!parse({"voxel.exe","--help","--no-frustum"}).valid);
    const auto off=parse({"voxel.exe","--no-frustum","--benchmark","away","--no-vsync"});
    assert(off.valid && off.enabled && !off.frustumCullingEnabled && off.swapInterval==0);
    assert(parse({"voxel.exe","--benchmark","overview"}).workload==BenchmarkScene::Arena);
    for (const auto& value:std::vector<std::pair<const char*,BenchmarkScene>>{
        {"arena",BenchmarkScene::Arena},{"islands8",BenchmarkScene::Islands8},{"islands64",BenchmarkScene::Islands64}}) {
        const auto parsed=parse({"voxel.exe","--benchmark-scene",value.first,"--benchmark","away","--no-vsync","--no-frustum"});
        assert(parsed.valid&&parsed.enabled&&parsed.workload==value.second&&parsed.scene==BenchmarkCase::Away);
        assert(parsed.swapInterval==0&&!parsed.frustumCullingEnabled);
    }
    for(const auto& bad:std::vector<std::vector<const char*>>{
        {"voxel.exe","--benchmark-scene","arena"},{"voxel.exe","--benchmark","away","--benchmark-scene"},
        {"voxel.exe","--benchmark","away","--benchmark-scene","unknown"},
        {"voxel.exe","--benchmark","away","--benchmark-scene","arena","--benchmark-scene","islands64"},
        {"voxel.exe","--help","--benchmark-scene","arena"}})
        assert(!parseBenchmarkArguments(static_cast<int>(bad.size()),bad.data()).valid);
    assert(!parse({"voxel.exe","--benchmark","overview"}).gpuTimingEnabled);
    assert(parse({"voxel.exe","--gpu-timing","--benchmark","overview"}).gpuTimingEnabled);
    assert(!parse({"voxel.exe","--gpu-timing"}).valid);
    assert(!parse({"voxel.exe","--benchmark","away","--gpu-timing","--gpu-timing"}).valid);
    const auto one=parse({"voxel.exe","--benchmark","overview"});assert(one.valid&&one.enabled&&one.swapInterval==1);
    const auto two=parse({"voxel.exe","--no-vsync","--benchmark","away"});
    assert(two.valid&&two.scene==BenchmarkCase::Away&&two.swapInterval==0);
    for(const auto& bad:std::vector<std::vector<const char*>>{
        {"voxel.exe","--benchmark"},{"voxel.exe","--benchmark","other"},{"voxel.exe","--no-vsync"},
        {"voxel.exe","--help","--no-vsync"},{"voxel.exe","--benchmark","away","--benchmark","overview"},
        {"voxel.exe","--benchmark","away","--no-vsync","--no-vsync"},{"voxel.exe","--unknown"}})
        assert(!parseBenchmarkArguments(static_cast<int>(bad.size()),bad.data()).valid);
    assert(!parseBenchmarkArguments(0,nullptr).valid);
}
void phasesAndStatistics() {
    BenchmarkSession session;assert(beginBenchmark(session,{0.2,0.6,10}));
    const auto capacity=session.samples.capacity();
    assert(recordBenchmarkInterval(session,0.1,counts())&&session.phase==BenchmarkPhase::WarmingUp);
    assert(recordBenchmarkInterval(session,0.11,counts())&&session.phase==BenchmarkPhase::Capturing);
    assert(session.samples.empty()&&near(session.warmedSeconds,0.21));
    for(double seconds:{0.1,0.2,0.3})assert(recordBenchmarkInterval(session,seconds,counts()));
    assert(session.phase==BenchmarkPhase::Completed&&session.samples.size()==3&&session.samples.capacity()==capacity);
    assert(near(session.performance.session.elapsedSeconds,0.6)&&near(framesPerSecond(session.performance.session),5));
    assert(near(averageFrameMilliseconds(session.performance.session),200)&&near(session.performance.session.maxFrameSeconds,0.3));
    assert(!recordBenchmarkInterval(session,1,counts())&&session.samples.size()==3);
    abortBenchmark(session,BenchmarkAbort::FocusLost);assert(session.phase==BenchmarkPhase::Completed);
    const auto original=session.samples.size();
    assert(!beginBenchmark(session,{-1,1,10})&&session.samples.size()==original);
    assert(!beginBenchmark(session,{0,0,10})&&!beginBenchmark(session,{0,1,0}));
    assert(!beginBenchmark(session,{0,1,std::numeric_limits<std::size_t>::max()}));
}
void aborts() {
    BenchmarkSession session;
    assert(beginBenchmark(session,{0,1,1}));recordBenchmarkInterval(session,0.1,counts());
    assert(session.phase==BenchmarkPhase::Aborted&&session.reason==BenchmarkAbort::SampleLimit&&session.samples.size()==1);
    assert(beginBenchmark(session,{0,1,10}));recordBenchmarkInterval(session,0.1,counts());
    auto changed=counts();++changed.lineVerticesSubmitted;
    assert(!recordBenchmarkInterval(session,0.1,changed)&&session.reason==BenchmarkAbort::CountersChanged&&session.samples.size()==1);
    for(double value:{0.0,-0.1,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        assert(beginBenchmark(session,{0,1,10}));assert(!recordBenchmarkInterval(session,value,counts()));
        assert(session.reason==BenchmarkAbort::InvalidInterval&&session.samples.empty());
    }
    for (int field=0;field<3;++field) {
        assert(beginBenchmark(session,{0,1,10}));recordBenchmarkInterval(session,0.1,counts());
        auto other=counts();
        if(field==0)++other.meshesConsidered;
        if(field==1)++other.meshesSubmitted;
        if(field==2)++other.meshesCulled;
        assert(!recordBenchmarkInterval(session,0.1,other) && session.reason==BenchmarkAbort::CountersChanged);
    }
    for(auto reason:{BenchmarkAbort::FocusLost,BenchmarkAbort::FramebufferChanged,BenchmarkAbort::WindowClosed}) {
        assert(beginBenchmark(session,{0,1,10}));abortBenchmark(session,reason);
        assert(session.phase==BenchmarkPhase::Aborted&&session.reason==reason);
    }
}
void exportFiles() {
    BenchmarkSession session;assert(beginBenchmark(session,{0,0.3,10}));
    recordBenchmarkInterval(session,0.1,counts());recordBenchmarkInterval(session,0.2,counts());
    assert(session.phase==BenchmarkPhase::Completed);
    const auto root=std::filesystem::current_path()/"benchmark-test-output";
    std::filesystem::path first,second;std::string error;
    assert(saveBenchmark(root,BenchmarkCase::Overview,session,{{"note","one\ntwo"}},first,error));
    const auto original=read(first/"frames.csv");
    assert(saveBenchmark(root,BenchmarkCase::Overview,session,{},second,error)&&first!=second);
    assert(read(first/"frames.csv")==original);
    assert(original.starts_with("sample,frame_seconds,blocks,draws,triangles,line_vertices,meshes_considered,meshes_submitted,meshes_culled\n"));
    std::istringstream lines(original);std::string line;std::getline(lines,line);
    for(std::size_t i=0;i<2;++i) {
        assert(static_cast<bool>(std::getline(lines,line)));std::istringstream fields(line);std::string field;
        std::getline(fields,field,',');assert(std::stoull(field)==i);
        std::getline(fields,field,',');assert(near(std::stod(field),i==0?0.1:0.2));
        assert(line.ends_with(",1055,13,4540,4,4,4,0"));
    }
    assert(!std::getline(lines,line));
    const auto summary=read(first/"summary.txt");
    assert(summary.find("status=completed\n")!=std::string::npos&&summary.find("note=one two\n")!=std::string::npos);
    assert(summary.find("format_version=4\n")!=std::string::npos);
    assert(summary.find("last_meshes_considered=4\nlast_meshes_submitted=4\nlast_meshes_culled=0\n")!=std::string::npos);
    assert(summary.find("samples=2\n")!=std::string::npos&&!std::filesystem::exists(first/"frames.csv.tmp"));
    assert(summary.find("gpu_timing=off\n")!=std::string::npos && !std::filesystem::exists(first/"gpu_samples.csv"));
    GpuTimingSession gpu;assert(beginGpuTiming(gpu,10));
    assert(appendGpuTimingSample(gpu,true));assert(recordGpuTimingResult(gpu,0,0));
    assert(appendGpuTimingSample(gpu,false));finalizeGpuTiming(gpu);
    std::filesystem::path timed;
    assert(saveBenchmark(root,BenchmarkCase::Overview,session,{},timed,error,&gpu));
    assert(read(timed/"gpu_samples.csv")=="sample,gpu_status,gpu_elapsed_ns\n0,ready,0\n1,skipped,\n");
    const auto gpuSummary=read(timed/"summary.txt");
    assert(gpuSummary.find("gpu_ready_samples=1\n")!=std::string::npos);
    assert(gpuSummary.find("gpu_samples=2\ngpu_ready_samples=1\ngpu_skipped_samples=1\ngpu_unavailable_samples=0\ngpu_coverage=0.5\n")!=std::string::npos);
    assert(gpuSummary.find("gpu_mean_ms=0\ngpu_max_ms=0\n")!=std::string::npos);
    GpuTimingSession noResults;assert(beginGpuTiming(noResults,10));
    assert(appendGpuTimingSample(noResults,true)&&appendGpuTimingSample(noResults,false));finalizeGpuTiming(noResults);
    std::filesystem::path unavailable;
    assert(saveBenchmark(root,BenchmarkCase::Overview,session,{},unavailable,error,&noResults));
    assert(read(unavailable/"summary.txt").find("gpu_mean_ms=unavailable\ngpu_max_ms=unavailable\n")!=std::string::npos);
    std::filesystem::path unchanged=first;
    GpuTimingSession bad;assert(beginGpuTiming(bad,10));
    assert(!saveBenchmark(root,BenchmarkCase::Overview,session,{},unchanged,error,&bad)&&unchanged==first);
    finalizeGpuTiming(bad);assert(!saveBenchmark(root,BenchmarkCase::Overview,session,{},unchanged,error,&bad));
    assert(!saveBenchmark(root,BenchmarkCase::Overview,session,{{"gpu_mean_ms","forged"}},unchanged,error));
    assert(!saveBenchmark(root,BenchmarkCase::Overview,session,{{"status","forged"}},unchanged,error)&&unchanged==first);
    assert(!saveBenchmark(root,BenchmarkCase::Overview,session,{{"bad\nkey","x"}},unchanged,error));
    assert(!saveBenchmark(root,BenchmarkCase::Overview,session,{{"last_meshes_culled","forged"}},unchanged,error));
    BenchmarkSession aborted;assert(beginBenchmark(aborted,{0,1,10}));abortBenchmark(aborted,BenchmarkAbort::FocusLost);
    std::filesystem::path partial;
    assert(saveBenchmark(root,BenchmarkCase::Away,aborted,{},partial,error));
    assert(read(partial/"summary.txt").find("status=aborted\nabort_reason=focus_lost\n")!=std::string::npos);
    // Remove only the exact test files and empty directories created by this test; no recursive delete
    for(const auto& directory:{first,second,partial,timed,unavailable}) {
        if(std::filesystem::exists(directory/"gpu_samples.csv"))assert(std::filesystem::remove(directory/"gpu_samples.csv"));
        assert(std::filesystem::remove(directory/"frames.csv"));assert(std::filesystem::remove(directory/"summary.txt"));
        assert(std::filesystem::remove(directory));
    }
}
} // namespace

int run() {
    arguments();phasesAndStatistics();aborts();exportFiles();
    std::cout<<"Benchmark tests passed; CLI, warm-up, bounded capture, aborts, raw CSV and non-overwriting reports"<<'\n';
return 0;
}
const bool registered=test_harness::add("benchmark",run);
}
