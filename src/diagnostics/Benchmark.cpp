// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Benchmark.hpp"
#include "GpuTiming.hpp"
#include "terrain/ViewDistance.hpp"
#include <chrono>
#include <charconv>
#include <algorithm>
#include <limits>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <new>
#include <set>
#include <string_view>

namespace {
BenchmarkCommand invalidCommand(const char* reason) {
    BenchmarkCommand result;result.error=reason;return result;
}
bool sameCounters(const RenderCounters& a,const RenderCounters& b) {
    return a.blocksSubmitted==b.blocksSubmitted && a.drawCalls==b.drawCalls
        && a.indicesSubmitted==b.indicesSubmitted && a.lineVerticesSubmitted==b.lineVerticesSubmitted
        && a.meshesConsidered==b.meshesConsidered && a.meshesSubmitted==b.meshesSubmitted && a.meshesCulled==b.meshesCulled && a.nonIndexedTriangles==b.nonIndexedTriangles;
}
std::string oneLine(std::string value) {
    for (char& c:value) if (c=='\r' || c=='\n') c=' ';
    return value;
}
bool validKey(const std::string& key) {
    if (key.empty()) return false;
    for (unsigned char c:key)
        if (!((c>='a'&&c<='z') || (c>='A'&&c<='Z') || (c>='0'&&c<='9') || c=='_' || c=='-' || c=='.')) return false;
    return true;
}
// A zero host duration is valid; reserve unavailable for an absent measurement.
bool validHostDuration(double seconds) {
    return std::isfinite(seconds) && seconds>=0.0
        && seconds<=std::numeric_limits<double>::max()/1000.0;
}
struct HostStatistics {
    std::size_t samples=0;
    long double totalSeconds=0.0L;
    double maxSeconds=0.0;
};
bool collectHostStatistics(const BenchmarkSession& session,HostStatistics& stats) {
    for (const auto& sample:session.samples) {
        if (sample.hostDrawSeconds.has_value()!=session.hostTimingEnabled) return false;
        if (!sample.hostDrawSeconds.has_value()) continue;
        const double seconds=*sample.hostDrawSeconds;
        if (!validHostDuration(seconds)) return false;
        ++stats.samples;stats.totalSeconds+=static_cast<long double>(seconds);
        stats.maxSeconds=std::max(stats.maxSeconds,seconds);
        if (!std::isfinite(stats.totalSeconds)) return false;
    }
    return true;
}
} // namespace

BenchmarkCommand parseBenchmarkArguments(int argc,const char* const* argv) {
    if (argc<1 || argv==nullptr) return invalidCommand("invalid argument array");
    BenchmarkCommand result;
    bool haveSwapFlag=false,haveFrustumFlag=false,haveSceneFlag=false,haveGpuFlag=false,haveHostFlag=false;
    for (int i=1;i<argc;++i) {
        if (argv[i]==nullptr) return invalidCommand("null argument");
        const std::string_view arg(argv[i]);
        if (arg=="--help") {
            if (argc!=2) return invalidCommand("--help must be used alone");
            result.help=true;
        } else if(arg=="--developer" || arg=="--toggle-sprint" || arg=="--invert-y") {
            auto& flag=arg=="--developer"?result.developer:arg=="--toggle-sprint"?result.toggleSprint:result.invertY;
            if(flag)return invalidCommand("duplicate gameplay flag");
            flag=true;
        } else if(arg=="--normal-y"||arg=="--hold-sprint"){
            auto& flag=arg=="--normal-y"?result.normalY:result.holdSprint;
            if(flag)return invalidCommand("duplicate gameplay flag");
            flag=true;
        } else if(arg=="--view-distance") {
            if(result.viewDistance || ++i>=argc || !argv[i])return invalidCommand("expected one view distance");
            result.viewDistance=parseViewDistance(argv[i]);
            if(!result.viewDistance)return invalidCommand("view distance must be 12..32 chunks");
        } else if(arg=="--texture-quality" || arg=="--textures") {
            if(result.textureQuality || ++i>=argc || !argv[i])return invalidCommand("expected one texture quality");
            const std::string_view quality(argv[i]);
            if(quality=="low")result.textureQuality=TextureQuality::Low;
            else if(quality=="medium")result.textureQuality=TextureQuality::Medium;
            else if(quality=="high")result.textureQuality=TextureQuality::High;
            else return invalidCommand("texture quality must be low, medium or high");
        } else if (arg=="--world") {
            if (result.world || ++i>=argc || !argv[i]) return invalidCommand("expected one world profile");
            const std::string_view name(argv[i]);
            if (name=="classic") result.world = TerrainProfile::Classic;
            else if (name=="uplands") result.world = TerrainProfile::Uplands;
            else if (name=="strata") result.world = TerrainProfile::Strata;
            else if (name=="hollows") result.world = TerrainProfile::Hollows;
            else if(name=="reaches")result.world=TerrainProfile::Reaches;
            else if(name=="natural")result.world=TerrainProfile::Natural;
            else if(name=="plains-v2")result.world=TerrainProfile::Meadow;
            else if(name=="highlands-v2")result.world=TerrainProfile::Crags;
            else if(name=="geology")result.world=TerrainProfile::Geology;
            else if(name=="geology-v9")result.world=TerrainProfile::GeologyV9;else if(name=="geology-v8")result.world=TerrainProfile::GeologyV8;else if(name=="geology-v7")result.world=TerrainProfile::GeologyV7;else if(name=="geology-v6")result.world=TerrainProfile::GeologyV6;else if(name=="geology-v5")result.world=TerrainProfile::GeologyV5;else if(name=="geology-v4")result.world=TerrainProfile::GeologyV4;else if(name=="geology-v3")result.world=TerrainProfile::GeologyV3;
            else if(name=="geology-v2")result.world=TerrainProfile::GeologyV2;
            else if(name=="wilds")result.world=TerrainProfile::Wilds;
            else if(name=="plains")result.world=TerrainProfile::Plains;
            else if(name=="highlands")result.world=TerrainProfile::Highlands;
            else if(name=="frontier")result.world=TerrainProfile::Frontier;
            else if(name=="frontier-legacy")result.world=TerrainProfile::FrontierLegacy;
            else return invalidCommand("unknown world profile");
        } else if(arg=="--resume"){
            if(result.loadWorld||result.saveWorld||++i>=argc||!argv[i]||!*argv[i])
                return invalidCommand("expected one exclusive resume path");
            result.resume=true;
            result.loadWorld=result.saveWorld=std::filesystem::path(argv[i]);
        } else if (arg=="--load" || arg=="--save") {
            auto& target=arg=="--load" ? result.loadWorld : result.saveWorld;
            if(target || ++i>=argc || !argv[i] || !*argv[i])return invalidCommand("expected one save path");
            target=std::filesystem::path(argv[i]);
        } else if (arg=="--seed") {
            if (result.seed || ++i>=argc || !argv[i]) return invalidCommand("expected one seed");
            const std::string_view value(argv[i]);
            std::uint32_t seed = 0;
            const auto end = value.data() + value.size();
            const auto parsed = std::from_chars(value.data(), end, seed);
            if (parsed.ec != std::errc{} || parsed.ptr != end)
                return invalidCommand("seed must be an unsigned decimal integer up to 4294967295");
            result.seed = seed;
        } else if (arg=="--benchmark") {
            if (result.enabled || i+1>=argc || argv[i+1]==nullptr) return invalidCommand("expected one benchmark case");
            const std::string_view name(argv[++i]);
            if (name=="overview") result.scene=BenchmarkCase::Overview;
            else if (name=="away") result.scene=BenchmarkCase::Away;
            else return invalidCommand("benchmark case must be overview or away");
            result.enabled=true;
        } else if (arg=="--benchmark-scene") {
            if (haveSceneFlag || i+1>=argc || argv[i+1]==nullptr) return invalidCommand("expected one benchmark scene");
            haveSceneFlag=true;const std::string_view name(argv[++i]);
            if (name=="arena") result.workload=BenchmarkScene::Arena;
            else if (name=="islands8") result.workload=BenchmarkScene::Islands8;
            else if (name=="islands64") result.workload=BenchmarkScene::Islands64;
            else return invalidCommand("scene must be arena, islands8 or islands64");
        } else if (arg=="--host-timing") {
            if (haveHostFlag) return invalidCommand("duplicate --host-timing");
            haveHostFlag=true;result.hostTimingEnabled=true;
        } else if (arg=="--gpu-timing") {
            if (haveGpuFlag) return invalidCommand("duplicate --gpu-timing");
            haveGpuFlag=true;result.gpuTimingEnabled=true;
        } else if (arg=="--no-frustum") {
            if (haveFrustumFlag) return invalidCommand("duplicate --no-frustum");
            haveFrustumFlag=true;result.frustumCullingEnabled=false;
        } else if (arg=="--no-vsync") {
            if (haveSwapFlag) return invalidCommand("duplicate --no-vsync");
            haveSwapFlag=true;result.swapInterval=0;
        } else return invalidCommand("unknown command-line argument");
    }
    if(result.developer && (result.saveWorld || result.loadWorld || result.enabled))
        return invalidCommand("developer sessions are separate from world files and benchmarks");
    if(result.loadWorld && (result.world || result.seed))return invalidCommand("loaded settings cannot be overridden");
    if((result.normalY&&result.invertY)||(result.holdSprint&&result.toggleSprint))
        return invalidCommand("conflicting control options");
    if(!result.resume && result.loadWorld && result.saveWorld && *result.loadWorld==*result.saveWorld)return invalidCommand("choose a new save path");
    if (result.enabled && (result.world || result.seed || result.loadWorld || result.saveWorld)) return invalidCommand("fixed benchmarks reject world options");
    if (haveHostFlag && !result.enabled) return invalidCommand("--host-timing requires --benchmark");
    if (haveGpuFlag && !result.enabled) return invalidCommand("--gpu-timing requires --benchmark");
    if (haveSceneFlag && !result.enabled) return invalidCommand("--benchmark-scene requires --benchmark");
    if (haveSwapFlag && !result.enabled) return invalidCommand("--no-vsync requires --benchmark");
    if(result.enabled && result.viewDistance)return invalidCommand("fixed benchmarks reject view-distance overrides");
    if(result.enabled && result.textureQuality)return invalidCommand("fixed render benchmarks use low textures");
    result.valid=true;
    return result;
}

const char* benchmarkCaseName(BenchmarkCase scene) {
    switch (scene) {
        case BenchmarkCase::Overview:return "overview";
        case BenchmarkCase::Away:return "away";
    }
    return "unknown";
}

bool beginBenchmark(BenchmarkSession& session,const BenchmarkPlan& plan,bool hostTimingEnabled) {
    if (!std::isfinite(plan.warmupSeconds) || plan.warmupSeconds<0.0
        || !std::isfinite(plan.captureSeconds) || plan.captureSeconds<=0.0
        || plan.maxSamples==0 || plan.maxSamples>BenchmarkHardSampleLimit) return false;
    BenchmarkSession next;next.plan=plan;next.hostTimingEnabled=hostTimingEnabled;
    next.phase=plan.warmupSeconds==0.0?BenchmarkPhase::Capturing:BenchmarkPhase::WarmingUp;
    try { next.samples.reserve(plan.maxSamples); }
    catch (const std::bad_alloc&) { return false; }
    session=std::move(next);
    return true;
}

void abortBenchmark(BenchmarkSession& session,BenchmarkAbort reason) {
    if (session.phase==BenchmarkPhase::Completed || session.phase==BenchmarkPhase::Aborted) return;
    session.phase=BenchmarkPhase::Aborted;session.reason=reason;
}

bool recordBenchmarkInterval(BenchmarkSession& session,double seconds,const RenderCounters& counters,
    std::optional<double> hostDrawSeconds) {
    if (session.phase==BenchmarkPhase::Completed || session.phase==BenchmarkPhase::Aborted) return false;
    if (!std::isfinite(seconds) || seconds<=0.0) {
        abortBenchmark(session,BenchmarkAbort::InvalidInterval);return false;
    }
    if (hostDrawSeconds.has_value()!=session.hostTimingEnabled
        || (hostDrawSeconds.has_value() && !validHostDuration(*hostDrawSeconds))) {
        abortBenchmark(session,BenchmarkAbort::InvalidHostTiming);return false;
    }
    if (session.phase==BenchmarkPhase::WarmingUp) {
        if (!std::isfinite(session.warmedSeconds+seconds)) {
            abortBenchmark(session,BenchmarkAbort::InvalidInterval);return false;
        }
        session.warmedSeconds+=seconds;
        // Discard the entire crossing interval: it belongs to warm-up, not the capture
        if (session.warmedSeconds>=session.plan.warmupSeconds) session.phase=BenchmarkPhase::Capturing;
        return true;
    }
    if (!session.samples.empty() && !sameCounters(counters,session.samples.front().counters)) {
        abortBenchmark(session,BenchmarkAbort::CountersChanged);return false;
    }
    if (session.samples.size()>=session.plan.maxSamples) {
        abortBenchmark(session,BenchmarkAbort::SampleLimit);return false;
    }
    if (!std::isfinite(session.performance.session.elapsedSeconds+seconds)) {
        abortBenchmark(session,BenchmarkAbort::InvalidInterval);return false;
    }
    if (!recordFrameSample(session.performance,seconds,counters)) {
        abortBenchmark(session,BenchmarkAbort::InvalidInterval);return false;
    }
    session.samples.push_back({seconds,counters,hostDrawSeconds}); // Capacity was reserved before warm-up
    if (session.performance.session.elapsedSeconds>=session.plan.captureSeconds) session.phase=BenchmarkPhase::Completed;
    else if (session.samples.size()==session.plan.maxSamples) abortBenchmark(session,BenchmarkAbort::SampleLimit);
    return true;
}

const char* benchmarkAbortName(BenchmarkAbort reason) {
    switch (reason) {
        case BenchmarkAbort::None:return "none";
        case BenchmarkAbort::InvalidInterval:return "invalid_interval";
        case BenchmarkAbort::CountersChanged:return "counters_changed";
        case BenchmarkAbort::SampleLimit:return "sample_limit";
        case BenchmarkAbort::FocusLost:return "focus_lost";
        case BenchmarkAbort::FramebufferChanged:return "framebuffer_changed";
        case BenchmarkAbort::WindowClosed:return "window_closed";
        case BenchmarkAbort::GraphicsError:return "graphics_error";
        case BenchmarkAbort::GpuTimingError:return "gpu_timing_error";
        case BenchmarkAbort::InvalidHostTiming:return "invalid_host_timing";
    }
    return "unknown";
}

bool saveBenchmark(const std::filesystem::path& root,BenchmarkCase scene,const BenchmarkSession& session,
    const BenchmarkMetadata& metadata,std::filesystem::path& savedDirectory,std::string& error,
    const GpuTimingSession* gpuTiming) {
    error.clear();
    if ((scene!=BenchmarkCase::Overview && scene!=BenchmarkCase::Away)
        || (session.phase!=BenchmarkPhase::Completed && session.phase!=BenchmarkPhase::Aborted)) {
        error="benchmark has no final result";return false;
    }
    if (gpuTiming!=nullptr && (!validFinalGpuTiming(*gpuTiming) || gpuTiming->samples.size()!=session.samples.size())) {
        error="GPU timing rows must be finalized and match accepted frame samples";return false;
    }
    HostStatistics hostStats;
    if (!collectHostStatistics(session,hostStats)) {
        error="host timing values must match the session mode and remain finite/nonnegative";return false;
    }
    const auto gpuStats=gpuTiming!=nullptr?gpuTimingStatistics(*gpuTiming):GpuTimingStatistics{};
    std::set<std::string> keys={"format_version","status","abort_reason","scope","case","warmup_target_seconds",
        "warmup_measured_seconds","capture_target_seconds","sample_limit","samples","active_sampled_seconds",
        "fps","average_frame_ms","max_frame_ms","last_blocks","last_draws","last_triangles","last_line_vertices","last_meshes_considered","last_meshes_submitted","last_meshes_culled","gpu_timing","gpu_timing_scope","gpu_samples","gpu_ready_samples",
        "gpu_skipped_samples","gpu_unavailable_samples","gpu_coverage","gpu_mean_ms","gpu_max_ms",
        "host_timing","host_timing_scope","host_samples","host_mean_ms","host_max_ms"};
    for (const auto& [key,value]:metadata) {
        (void)value;
        if (!validKey(key) || !keys.insert(key).second) {error="invalid or duplicate metadata key";return false;}
    }
    std::error_code ec;
    std::filesystem::create_directories(root,ec);
    if (ec) {error="cannot create benchmark output root: "+ec.message();return false;}
    const auto stamp=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    std::filesystem::path directory;
    bool created=false;
    for (int attempt=0;attempt<1000;++attempt) {
        directory=root/(std::string(benchmarkCaseName(scene))+"-"+std::to_string(stamp)+"-"+std::to_string(attempt));
        created=std::filesystem::create_directory(directory,ec);
        if (ec) {error="cannot reserve benchmark directory: "+ec.message();return false;}
        if (created) break;
    }
    if (!created) {error="benchmark directory attempts exhausted";return false;}
    std::ofstream frames(directory/"frames.csv.tmp");frames.imbue(std::locale::classic());
    frames<<"sample,frame_seconds,blocks,draws,triangles,line_vertices,meshes_considered,meshes_submitted,meshes_culled\n"<<std::setprecision(17);
    for (std::size_t i=0;i<session.samples.size();++i) {
        const auto& sample=session.samples[i];const auto& c=sample.counters;
        frames<<i<<','<<sample.seconds<<','<<c.blocksSubmitted<<','<<c.drawCalls<<','
            <<submittedTriangles(c)<<','<<c.lineVerticesSubmitted<<','<<c.meshesConsidered<<','<<c.meshesSubmitted<<','<<c.meshesCulled<<'\n';
    }
    frames.close();
    if (!frames) {error="failed to write benchmark CSV; partial files preserved";return false;}
    if (session.hostTimingEnabled) {
        std::ofstream hostFile(directory/"host_samples.csv.tmp");hostFile.imbue(std::locale::classic());
        hostFile<<"sample,host_draw_seconds\n"<<std::setprecision(17);
        for (std::size_t i=0;i<session.samples.size();++i)
            hostFile<<i<<','<<*session.samples[i].hostDrawSeconds<<'\n';
        hostFile.close();
        if (!hostFile) {error="failed to write host samples; partial files preserved";return false;}
    }
    if (gpuTiming!=nullptr) {
        std::ofstream gpuFile(directory/"gpu_samples.csv.tmp");gpuFile.imbue(std::locale::classic());
        if (!writeGpuTimingCsv(gpuFile,*gpuTiming)) {error="failed to write GPU samples";return false;}
        gpuFile.close();
        if (!gpuFile) {error="failed to close GPU samples";return false;}
    }
    std::ofstream summary(directory/"summary.txt.tmp");summary.imbue(std::locale::classic());summary<<std::setprecision(17);
    const auto& stats=session.performance.session;
    summary<<"format_version=4\nstatus="<<(session.phase==BenchmarkPhase::Completed?"completed":"aborted")
        <<"\nabort_reason="<<benchmarkAbortName(session.reason)<<"\nscope=static_render_swap_cadence\ncase="<<benchmarkCaseName(scene)
        <<"\nwarmup_target_seconds="<<session.plan.warmupSeconds<<"\nwarmup_measured_seconds="<<session.warmedSeconds
        <<"\ncapture_target_seconds="<<session.plan.captureSeconds<<"\nsample_limit="<<session.plan.maxSamples
        <<"\nsamples="<<stats.sampleCount<<"\nactive_sampled_seconds="<<stats.elapsedSeconds
        <<"\nfps="<<framesPerSecond(stats)<<"\naverage_frame_ms="<<averageFrameMilliseconds(stats)
        <<"\nmax_frame_ms="<<stats.maxFrameSeconds*1000<<"\nlast_blocks="<<stats.lastFrame.blocksSubmitted
        <<"\nlast_draws="<<stats.lastFrame.drawCalls<<"\nlast_triangles="<<submittedTriangles(stats.lastFrame)
        <<"\nlast_line_vertices="<<stats.lastFrame.lineVerticesSubmitted
        <<"\nlast_meshes_considered="<<stats.lastFrame.meshesConsidered
        <<"\nlast_meshes_submitted="<<stats.lastFrame.meshesSubmitted
        <<"\nlast_meshes_culled="<<stats.lastFrame.meshesCulled<<'\n';
    summary<<"gpu_timing="<<(gpuTiming!=nullptr?"on":"off")
        <<"\ngpu_timing_scope="<<(gpuTiming!=nullptr?(session.hostTimingEnabled?"GL_TIME_ELAPSED around drawFrame; includes clear/world/lines and host timestamp calls; excludes swap":"GL_TIME_ELAPSED around drawFrame; includes clear/world/lines; excludes swap"):"not_requested")
        <<"\ngpu_samples="<<(gpuTiming!=nullptr?gpuTiming->samples.size():0)
        <<"\ngpu_ready_samples="<<gpuStats.ready<<"\ngpu_skipped_samples="<<gpuStats.skipped
        <<"\ngpu_unavailable_samples="<<gpuStats.unavailable
        <<"\ngpu_coverage="<<(gpuTiming!=nullptr&&!gpuTiming->samples.empty()?static_cast<double>(gpuStats.ready)/gpuTiming->samples.size():0.0)
        <<"\ngpu_mean_ms=";
    if (gpuStats.ready!=0) summary<<static_cast<double>(gpuStats.totalNanoseconds/gpuStats.ready/1000000.0L);
    else summary<<"unavailable";
    summary<<"\ngpu_max_ms=";
    if (gpuStats.ready!=0) summary<<static_cast<double>(gpuStats.maxNanoseconds)/1000000.0;
    else summary<<"unavailable";
    summary<<'\n';
    summary<<"host_timing="<<(session.hostTimingEnabled?"on":"off")
        <<"\nhost_timing_scope="<<(session.hostTimingEnabled
            ?"steady_clock around drawFrame; includes synchronous driver work and host waits inside drawFrame; excludes events/swap/query calls/sample storage"
            :"not_requested")
        <<"\nhost_samples="<<hostStats.samples<<"\nhost_mean_ms=";
    if (hostStats.samples!=0) summary<<static_cast<double>(hostStats.totalSeconds/hostStats.samples*1000.0L);
    else summary<<"unavailable";
    summary<<"\nhost_max_ms=";
    if (hostStats.samples!=0) summary<<hostStats.maxSeconds*1000.0;
    else summary<<"unavailable";
    summary<<'\n';
    for (const auto& [key,value]:metadata) summary<<key<<'='<<oneLine(value)<<'\n';
    summary.close();
    if (!summary) {error="failed to write benchmark summary; partial files preserved";return false;}
    std::filesystem::rename(directory/"frames.csv.tmp",directory/"frames.csv",ec);
    if (!ec && session.hostTimingEnabled) std::filesystem::rename(directory/"host_samples.csv.tmp",directory/"host_samples.csv",ec);
    if (!ec && gpuTiming!=nullptr) std::filesystem::rename(directory/"gpu_samples.csv.tmp",directory/"gpu_samples.csv",ec);
    if (!ec) std::filesystem::rename(directory/"summary.txt.tmp",directory/"summary.txt",ec);
    if (ec) {error="cannot publish completed report files: "+ec.message();return false;}
    savedDirectory=directory;
    return true;
}
