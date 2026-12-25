// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "RenderBenchmark.hpp"
#include "render/Renderer.hpp"
#include "app/Camera.hpp"
#include "BuildInfo.hpp"
#include "GpuTimer.hpp"
#include <GLFW/glfw3.h>
#include <cmath>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>

namespace {
using HostDrawClock=std::chrono::steady_clock;
static_assert(HostDrawClock::is_steady);
CameraState benchmarkCamera(BenchmarkCase scene,const BenchmarkSceneSpec& spec) {
    CameraState camera;
    camera.position={static_cast<float>(spec.renderEye[0]),static_cast<float>(spec.renderEye[1]),static_cast<float>(spec.renderEye[2])};
    const glm::vec3 target{static_cast<float>(spec.renderTarget[0]),static_cast<float>(spec.renderTarget[1]),static_cast<float>(spec.renderTarget[2])};
    const auto forward=glm::normalize(scene==BenchmarkCase::Overview?target-camera.position:camera.position-target);
    camera.yawDegrees=glm::degrees(std::atan2(forward.z,forward.x));
    camera.pitchDegrees=glm::degrees(std::asin(forward.y));
    return camera;
}
std::string number(double value) {
    std::ostringstream text;text.imbue(std::locale::classic());text<<std::setprecision(17)<<value;return text.str();
}
std::string pointText(const BoundsPoint& point) {
    return number(point[0])+","+number(point[1])+","+number(point[2]);
}
const char* glText(GLenum token) {
    const auto* value=glGetString(token);return value?reinterpret_cast<const char*>(value):"unavailable";
}
bool activeWindow(GLFWwindow* window) {
    return glfwGetWindowAttrib(window,GLFW_FOCUSED)==GLFW_TRUE
        && glfwGetWindowAttrib(window,GLFW_ICONIFIED)==GLFW_FALSE;
}
} // namespace

int runRenderBenchmark(GLFWwindow* window,const RendererState& renderer,const BenchmarkCommand& command,
    const BenchmarkPlan& plan) {
    if (window==nullptr || !command.valid || !command.enabled || command.help) return 2;
    try {
        const auto* spec=benchmarkSceneSpec(command.workload);
        if (spec==nullptr) {std::cerr<<"Unknown benchmark scene"<<'\n';return 1;}
        std::size_t cachedBlocks=0,cachedVertices=0,cachedIndices=0;
        for (const auto& mesh:renderer.meshes) {
            cachedBlocks+=mesh.representedBlocks;cachedVertices+=mesh.vertexCount;
            for (const auto& range:mesh.materials) cachedIndices+=range.indexCount;
        }
        if (renderer.meshes.size()!=spec->expectedMeshes || cachedBlocks!=spec->expectedRepresentedBlocks
            || cachedIndices!=spec->expectedTriangles*3 || renderer.verticalFovDegrees!=spec->verticalFovDegrees
            || renderer.nearPlane!=spec->nearPlane || renderer.farPlane!=spec->farPlane) {
            std::cerr<<"Renderer cache/projection does not match the selected benchmark scene"<<'\n';return 1;
        }
        BenchmarkSession session;
        if (!beginBenchmark(session,plan,command.hostTimingEnabled)) {std::cerr<<"Cannot initialize benchmark capture"<<'\n';return 1;}
        GpuTimingSession gpuTiming;
        GpuTimer gpuTimer;
        if (command.gpuTimingEnabled && (!beginGpuTiming(gpuTiming,plan.maxSamples) || !initializeGpuTimer(gpuTimer))) {
            std::cerr<<"GPU timer setup failed: no usable counter, active query or OpenGL error"<<'\n';return 1;
        }
        glfwSwapInterval(command.swapInterval);
        const CameraState camera=benchmarkCamera(command.scene,*spec);
        BenchmarkMetadata metadata={
            {"scene_id",spec->sceneId},{"benchmark_scene",spec->optionName},
            {"expected_world_regions",std::to_string(spec->expectedRegions)},
            {"expected_world_occupied_blocks",std::to_string(spec->expectedOccupiedBlocks)},
            {"cached_represented_blocks",std::to_string(cachedBlocks)},
            {"cached_vertices",std::to_string(cachedVertices)},{"cached_indices",std::to_string(cachedIndices)},{"physics_and_gameplay","excluded"},{"selection","crosshair_only"},
            {"build_configuration",VoxelBuildConfiguration},{"source_revision_at_configure",VoxelSourceRevisionAtConfigure},
            {"source_tree_at_configure",VoxelSourceTreeAtConfigure},{"build_info_scope","CMake configure-time context; not a binary fingerprint"},
            {"gl_vendor",glText(GL_VENDOR)},{"gl_renderer",glText(GL_RENDERER)},{"gl_version",glText(GL_VERSION)},
            {"requested_swap_interval",std::to_string(command.swapInterval)},
            {"frustum_culling",renderer.frustumCullingEnabled?"on":"off"},
            {"camera_render_eye",pointText({camera.position.x,camera.position.y,camera.position.z})},
            {"camera_yaw",number(camera.yawDegrees)},{"camera_pitch",number(camera.pitchDegrees)},
            {"vertical_fov_degrees",number(renderer.verticalFovDegrees)},
            {"near_plane",number(renderer.nearPlane)},{"far_plane",number(renderer.farPlane)},
            {"resident_meshes",std::to_string(renderer.meshes.size())}};
        if (command.hostTimingEnabled) {
            metadata.emplace_back("host_clock","std::chrono::steady_clock");
            metadata.emplace_back("host_clock_period_num",std::to_string(HostDrawClock::period::num));
            metadata.emplace_back("host_clock_period_den",std::to_string(HostDrawClock::period::den));
            metadata.emplace_back("host_clock_period_scope","nominal tick unit; not a precision or accuracy guarantee");
        }
        if (command.gpuTimingEnabled) {
            metadata.emplace_back("gpu_query_counter_bits",std::to_string(gpuTimer.counterBits));
            metadata.emplace_back("gpu_query_slots",std::to_string(GpuTimerSlotCount));
            metadata.emplace_back("gpu_post_capture_drain_limit_seconds",number(GpuTimerDrainSeconds));
            metadata.emplace_back("gpu_result_policy","availability polling; no blocking result read; late/missing results remain unavailable");
            metadata.emplace_back("gpu_counter_overflow_guard","host issue-to-read latency must fit reported counter range");
        }
        for (std::size_t i=0;i<renderer.meshes.size();++i) {
            const auto& mesh=renderer.meshes[i];Bounds3 rendered;
            if (!translateBounds(mesh.localBounds,{mesh.translation[0],mesh.translation[1],mesh.translation[2]},rendered)) {
                std::cerr<<"Invalid cached mesh bounds"<<'\n';return 1;
            }
            const std::string key="mesh."+std::to_string(i)+".";
            metadata.emplace_back(key+"chunk",std::to_string(mesh.chunk.x)+","+std::to_string(mesh.chunk.y)+","+std::to_string(mesh.chunk.z));
            metadata.emplace_back(key+"local_min",pointText(mesh.localBounds.min));
            metadata.emplace_back(key+"local_max",pointText(mesh.localBounds.max));
            metadata.emplace_back(key+"render_min",pointText(rendered.min));
            metadata.emplace_back(key+"render_max",pointText(rendered.max));
        }
        const std::string title="Benchmark "+std::string(spec->optionName)+" / "+benchmarkCaseName(command.scene);
        glfwSetWindowTitle(window,(title+" | focus window to start").c_str());
        std::cout<<"Benchmark scope: static rendering and swap-return cadence; focus the window and leave it unchanged"<<'\n';
        bool started=false,hasBaseline=false;
        int width=0,height=0;
        double previousSwap=0.0;
        while (session.phase==BenchmarkPhase::WarmingUp || session.phase==BenchmarkPhase::Capturing) {
            glfwPollEvents();
            if (glfwWindowShouldClose(window)) {abortBenchmark(session,BenchmarkAbort::WindowClosed);break;}
            int nextWidth=0,nextHeight=0;glfwGetFramebufferSize(window,&nextWidth,&nextHeight);
            if (!activeWindow(window) || nextWidth<=0 || nextHeight<=0) {
                if (started) {abortBenchmark(session,BenchmarkAbort::FocusLost);break;}
                glfwWaitEventsTimeout(0.05);continue;
            }
            if (!started) {
                started=true;width=nextWidth;height=nextHeight;
                int windowWidth=0,windowHeight=0;glfwGetWindowSize(window,&windowWidth,&windowHeight);
                metadata.emplace_back("window_width",std::to_string(windowWidth));
                metadata.emplace_back("window_height",std::to_string(windowHeight));
                metadata.emplace_back("framebuffer_width",std::to_string(width));
                metadata.emplace_back("framebuffer_height",std::to_string(height));
                glfwSetWindowTitle(window,(title+" | warming up").c_str());
            }
            if (nextWidth!=width || nextHeight!=height) {abortBenchmark(session,BenchmarkAbort::FramebufferChanged);break;}
            GpuTimerIssue gpuIssue=GpuTimerIssue::Busy;
            if (command.gpuTimingEnabled) {
                if (!collectGpuTimes(gpuTimer,gpuTiming)) {abortBenchmark(session,BenchmarkAbort::GpuTimingError);break;}
                gpuIssue=beginGpuFrame(gpuTimer);
                if (gpuIssue==GpuTimerIssue::Error) {abortBenchmark(session,BenchmarkAbort::GpuTimingError);break;}
            }
            // Host wall time excludes query boundaries and the enclosing swap call.
            const auto hostStart=command.hostTimingEnabled?HostDrawClock::now():HostDrawClock::time_point{};
            const auto counters=drawFrame(renderer,camera,{},width,height);
            const auto hostEnd=command.hostTimingEnabled?HostDrawClock::now():HostDrawClock::time_point{};
            std::optional<double> hostDrawSeconds;
            if (command.hostTimingEnabled)
                hostDrawSeconds=std::chrono::duration<double>(hostEnd-hostStart).count();
            const int gpuTicket=command.gpuTimingEnabled&&gpuIssue==GpuTimerIssue::Issued?endGpuFrame(gpuTimer):-1;
            glfwSwapBuffers(window);const double now=glfwGetTime();
            // Reject an interval interrupted by close/focus/resize before recording it
            glfwPollEvents();glfwGetFramebufferSize(window,&nextWidth,&nextHeight);
            if (glfwWindowShouldClose(window)) {abortBenchmark(session,BenchmarkAbort::WindowClosed);break;}
            if (!activeWindow(window)) {abortBenchmark(session,BenchmarkAbort::FocusLost);break;}
            if (nextWidth!=width || nextHeight!=height) {abortBenchmark(session,BenchmarkAbort::FramebufferChanged);break;}
            if (hasBaseline) {
                const auto previousPhase=session.phase;
                const auto previousSamples=session.samples.size();
                recordBenchmarkInterval(session,now-previousSwap,counters,hostDrawSeconds);
                if (command.gpuTimingEnabled && session.samples.size()>previousSamples) {
                    const bool issued=gpuIssue==GpuTimerIssue::Issued;
                    if (!appendGpuTimingSample(gpuTiming,issued) || (issued&&!associateGpuSample(gpuTimer,gpuTicket,previousSamples))) {
                        session.phase=BenchmarkPhase::Aborted;session.reason=BenchmarkAbort::GpuTimingError;break;
                    }
                }
                if (previousPhase==BenchmarkPhase::WarmingUp && session.phase==BenchmarkPhase::Capturing)
                    glfwSetWindowTitle(window,(title+" | capturing").c_str());
            }
            previousSwap=now;hasBaseline=true;
        }
        if (command.gpuTimingEnabled) {
            // Outside measurement: bounded collection; never force a result with glFinish.
            const double deadline=glfwGetTime()+GpuTimerDrainSeconds;
            while (pendingGpuSamples(gpuTimer) && glfwGetTime()<deadline) {
                if (!collectGpuTimes(gpuTimer,gpuTiming)) {
                    session.phase=BenchmarkPhase::Aborted;session.reason=BenchmarkAbort::GpuTimingError;break;
                }
                glfwPollEvents();
                if (glfwWindowShouldClose(window)) break;
                if (pendingGpuSamples(gpuTimer)) glfwWaitEventsTimeout(0.001);
            }
            finalizeGpuTiming(gpuTiming);
        }
        if (glGetError()!=GL_NO_ERROR) {
            // A GPU API error invalidates even a duration-complete capture
            session.phase=BenchmarkPhase::Aborted;session.reason=BenchmarkAbort::GraphicsError;
        }
        std::filesystem::path saved;std::string error;
        if (!saveBenchmark("benchmark-results",command.scene,session,metadata,saved,error,command.gpuTimingEnabled?&gpuTiming:nullptr)) {
            std::cerr<<"Benchmark export failed: "<<error<<'\n';return 1;
        }
        std::cout<<"Benchmark "<<(session.phase==BenchmarkPhase::Completed?"completed":"aborted")
            <<": "<<benchmarkAbortName(session.reason)<<'\n'
            <<formatPerformanceTitle(session.performance.session)<<" | samples "<<session.samples.size()<<'\n'
            <<"Saved benchmark: "<<saved.string()<<'\n';
        if (command.gpuTimingEnabled) {
            const auto stats=gpuTimingStatistics(gpuTiming);
            std::cout<<"GPU samples: ready "<<stats.ready<<"; skipped "<<stats.skipped<<"; unavailable "<<stats.unavailable<<'\n';
        }
        if (command.hostTimingEnabled)
            std::cout<<"Host draw samples: "<<session.samples.size()<<"; wall time includes driver waits, not exclusive CPU time"<<'\n';
        return session.phase==BenchmarkPhase::Completed?0:1;
    } catch (const std::exception& error) {
        std::cerr<<"Benchmark failed: "<<error.what()<<'\n';return 1;
    }
}
