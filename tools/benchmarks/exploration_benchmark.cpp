// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "diagnostics/Exploration.hpp"
#include "app/TerrainLoading.hpp"
#include "app/Camera.hpp"
#include "player/PlayerPhysics.hpp"
#include "player/PlayerView.hpp"
#include "render/SceneSpace.hpp"
#include "BuildInfo.hpp"
#include <GLFW/glfw3.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <string_view>
#include <cmath>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace {
using Clock = std::chrono::steady_clock;
double duration(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double>(b - a).count();
}
struct Memory {
    std::size_t working = 0, privateBytes = 0;
    bool valid = false;
};
Memory memory() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX info{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&info),
                             sizeof(info))) {
        return {info.WorkingSetSize, info.PrivateUsage, true};
    }
#endif
    return {};
}
struct Row {
    double interval, physics, loading, draw, x, y;
    int center, phase;
    bool meshWork, grounded, jumped;
    int workStage;
    std::size_t cached, draws, meshes;
    Memory mem;
    LoadingTimings timing;
    double swap;
    double z;
    int centerZ;
    std::size_t indices;
};
struct Shift {
    int start, end;
    double seconds;
};
int run(bool hidden, bool vsync, bool hills, bool survey) {
    glfwWindowHint(GLFW_VISIBLE, hidden ? GLFW_FALSE : GLFW_TRUE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    auto *window = glfwCreateWindow(960, 540, "Voxel Lab exploration capture", nullptr, nullptr);
    if (!window) {
        return 1;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL(glfwGetProcAddress)) {
        glfwDestroyWindow(window);
        return 1;
    }
    glfwSwapInterval(vsync ? 1 : 0);
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    TerrainStream stream(survey ? terrainPreset(TerrainProfile::Hollows,1337) :
                         hills ? TerrainSettings{} : TerrainSettings{1337, 0, 0});
    PlayerBody player;
    PlayerPhysicsState physics;
    RendererState renderer;
    TerrainLoading loading;
    auto &world = stream.regions.active;
    int result = 1;
    try {
        if (resetTerrainStream(stream, player) != StreamStatus::Updated ||
            !initializeRenderer(renderer, world)) {
            throw std::runtime_error("startup");
        }
        int markerY = 0;
        sampleTerrainHeight(stream.regions.settings, 0, 3, markerY);
        if (hills || survey) {
            if (!setBlock(world, 0, markerY + 1, 3, BlockType::Dirt) ||
                !setBlock(world, 0, 0, 4, BlockType::Air)) {
                throw std::runtime_error("edit setup");
            }
            MeshUpdateStats initial;
            if (!synchronizeMeshes(renderer, world, initial)) {
                throw std::runtime_error("edit meshes");
            }
        }
        if (survey) player.feet = {0,34,0};
        ExplorationRoute route;
        const int frameLimit = hills ? ExplorationHillsFrameLimit : ExplorationFrames;
        bool routeFinished = false;
        std::vector<Row> rows;
        rows.reserve(frameLimit);
        std::vector<Shift> shifts;
        shifts.reserve(16);
        CameraState camera;
        camera.yawDegrees = 0;
        camera.pitchDegrees = -15;
        Memory mem;
        const char *status = "completed";
        int shiftStart = -1;
        Clock::time_point shiftTime{};
        Clock::time_point previous{};
        for (int f = -120; f < frameLimit; ++f) {
            glfwPollEvents();
            int w = 0, h = 0;
            glfwGetFramebufferSize(window, &w, &h);
            if (glfwWindowShouldClose(window) || w != width || h != height ||
                (!hidden && !glfwGetWindowAttrib(window, GLFW_FOCUSED))) {
                status = "interrupted";
                break;
            }
            const auto a = Clock::now();
            const double velocity = f < 0   ? 0.0
                                    : hills ? route.velocity(player.feet[0])
                                            : explorationVelocity(f);
            PlayerPhysicsResult simulation;
            if (survey) {
                const double distance = explorationSurveyPosition(f);
                player.feet = {distance,34,distance};
                simulation.status = PlayerPhysicsStatus::Completed;
                invalidatePlayerHistory(physics);
            } else simulation = advancePlayerPhysics(world, player, physics, {velocity, 0, 0},
                                     hills && f >= 0 && !route.arrived && physics.grounded, ExplorationStep);
            if (simulation.status != PlayerPhysicsStatus::Completed ||
                (!hills && !survey && (!physics.grounded || simulation.motion.blocked[0]))) {
                status = "physics_failed";
                break;
            }
            const auto b = Clock::now();
            const bool pending = loading.job.has_value();
            const int workStage = pending ? static_cast<int>(loading.job->phase) : -1;
            const bool meshWork = pending && loading.job->phase == TerrainTransition::Phase::Complete;
            LoadingTimings timing;
            const auto phase = advanceTerrainLoading(loading, stream, renderer, player, &timing);
            const auto c = Clock::now();
            if (phase != StreamStatus::Stable && phase != StreamStatus::Preparing &&
                phase != StreamStatus::Ready && phase != StreamStatus::Updated) {
                status = "loading_failed";
                break;
            }
            if (f >= 0 && !pending && loading.job) {
                shiftStart = f;
                shiftTime = b;
            }
            if (phase == StreamStatus::Updated) {
                invalidatePlayerHistory(physics);
                if (shiftStart >= 0) {
                    shifts.push_back({shiftStart, f, duration(shiftTime, c)});
                    shiftStart = -1;
                }
            }
            const auto view = samplePlayerView(world, player, physics, !survey);
            if (view.status != PlayerViewStatus::Ready) {
                status = "view_failed";
                break;
            }
            const auto eye = worldToRenderPoint(view.eye);
            camera.position = {static_cast<float>(eye[0]), static_cast<float>(eye[1]),
                               static_cast<float>(eye[2])};
            camera.yawDegrees = (hills ? !route.returning : f < ExplorationLegFrames) ? 0 : 180;
            if (survey) {
                camera.yawDegrees = f < ExplorationLegFrames ? 45 : -135;
                camera.pitchDegrees = -35;
            }
            if (f % 60 == 0) {
                mem = memory();
            } else {
                mem = {};
            }
            const auto d = Clock::now();
            const auto counters = drawFrame(renderer, camera, {}, width, height);
            const auto e = Clock::now();
            if (glGetError() != GL_NO_ERROR) {
                status = "graphics_failed";
                break;
            }
            const auto swapStart=Clock::now();
            glfwSwapBuffers(window);
            const auto end = Clock::now();
            if (f >= 0) {
                rows.push_back({duration(previous, end), duration(a, b), duration(b, c), duration(d, e),
                                player.feet[0], player.feet[1], stream.center.x, static_cast<int>(phase),
                                meshWork, physics.grounded, simulation.jumped, workStage,
                                stream.regions.inactive.size(), counters.drawCalls, renderer.meshes.size(),
                                mem,timing,duration(swapStart,end),player.feet[2],stream.center.z,counters.indicesSubmitted});
            }
            previous = end;
            if (hills && route.arrived && physics.grounded && !loading.job && stream.center.x == 0) {
                routeFinished = true;
                break;
            }
        }
        if (std::string_view(status) == "completed") {
            if ((!hills && rows.size() != ExplorationFrames) || (hills && !routeFinished) ||
                shifts.size() != 8 || loading.job || std::abs(player.feet[0]) > 1e-6 || stream.center.x != 0) {
                status = "route_failed";
            }
            if ((hills || survey) && (queryBlock(world, 0, markerY + 1, 3).type != BlockType::Dirt ||
                          queryBlock(world, 0, 0, 4).status != BlockQueryStatus::Available ||
                          queryBlock(world, 0, 0, 4).type != BlockType::Air)) {
                status = "edit_restoration_failed";
            }
        }
        std::filesystem::path directory;
        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
        std::filesystem::create_directories("benchmark-results");
        for (int i = 0; i < 100; ++i) {
            directory = std::filesystem::path("benchmark-results") /
                        ("exploration-" + std::to_string(stamp) + "-" + std::to_string(i));
            if (std::filesystem::create_directory(directory)) {
                break;
            }
            directory.clear();
        }
        if (directory.empty()) {
            throw std::runtime_error("report destination");
        }
        std::ofstream csv(directory / "frames.csv");
        csv.imbue(std::locale::classic());
        csv << std::setprecision(17);
        csv << "sample,interval_s,physics_s,loading_s,draw_s,x,y,center_x,phase,mesh_work,grounded,jumped,work_"
               "stage,cached_regions,draws,meshes,"
               "working_set_bytes,private_commit_bytes,terrain_step_s,generation_s,mesh_build_s,upload_s,publication_s,swap_s,rebuilt_chunks,uploaded_meshes,upload_bytes,air_chunks,visited_keys,z,center_z,submitted_indices\n";
        std::vector<double> intervals;
        intervals.reserve(rows.size());
        std::size_t maxWorking = 0, maxPrivate = 0, memorySamples = 0;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto &r = rows[i];
            intervals.push_back(r.interval);
            csv << i << ',' << r.interval << ',' << r.physics << ',' << r.loading << ',' << r.draw << ',' << r.x
                << ',' << r.y << ',' << r.center << ',' << r.phase << ',' << r.meshWork << ',' << r.grounded
                << ',' << r.jumped << ',' << r.workStage << ',' << r.cached << ',' << r.draws << ',' << r.meshes
                << ',';
            if (r.mem.valid) {
                csv << r.mem.working;
            }
            csv << ',';
            if (r.mem.valid) {
                csv << r.mem.privateBytes;
            }
            csv << ',' << r.timing.terrainStep << ',' << r.timing.generation << ',' << r.timing.meshBuild
                << ',' << r.timing.upload << ',' << r.timing.publication << ',' << r.swap
                << ',' << r.timing.rebuilt << ',' << r.timing.uploaded << ',' << r.timing.uploadBytes
                << ',' << r.timing.airChunks << ',' << r.timing.visitedKeys << ',' << r.z << ',' << r.centerZ << ',' << r.indices << '\n';
            if (r.mem.valid) {
                ++memorySamples;
            }
            maxWorking = std::max(maxWorking, r.mem.working);
            maxPrivate = std::max(maxPrivate, r.mem.privateBytes);
        }
        csv.close();
        if (!csv) {
            throw std::runtime_error("frame export");
        }
        std::ofstream transitions(directory / "transitions.csv");
        transitions.imbue(std::locale::classic());
        transitions << std::setprecision(17) << "request_sample,commit_sample,wall_seconds\n";
        for (const auto &s : shifts) {
            transitions << s.start << ',' << s.end << ',' << s.seconds << '\n';
        }
        transitions.close();
        if (!transitions) {
            throw std::runtime_error("transition export");
        }
        std::ofstream report(directory / "summary.txt");
        report.imbue(std::locale::classic());
        report << std::setprecision(17);
        report << "format=exploration_v4\nroute="
               << (survey ? "hollows_diagonal_survey_v1" : hills ? "hills_jump_edits_x144_return_v1" : "flat_x144_return_v1") << "\nstatus=" << status
               << "\nbuild=" << VoxelBuildConfiguration
               << "\nsource_revision_at_configure=" << VoxelSourceRevisionAtConfigure
               << "\nsource_tree_at_configure=" << VoxelSourceTreeAtConfigure << "\nhidden=" << hidden
               << "\nrequested_swap_interval=" << vsync << "\nframebuffer=" << width << 'x' << height
               << "\nrenderer=" << glGetString(GL_RENDERER) << "\nsimulation_step_s=" << ExplorationStep
               << "\nminimum_surface_y=" << stream.regions.settings.minimumSurfaceY
               << "\nmaximum_surface_y=" << stream.regions.settings.maximumSurfaceY
               << "\nterrain_profile=" << terrainName(stream.regions.settings.profile)
               << "\ngenerator_version=" << static_cast<unsigned>(stream.regions.settings.profile)
               << "\nmovement=" << (survey ? "fixed_aerial_survey_y34" : "physical_walking")
               << "\nseed=1337\nexpected_edits=" << ((hills || survey) ? 2 : 0)
               << "\nsimulated_capture_seconds=" << rows.size() * ExplorationStep
               << "\nwarmup_updates=120\nsamples=" << rows.size() << "\ntransitions=" << shifts.size()
               << "\nsampled_peak_working_set_bytes=" << maxWorking
               << "\nsampled_peak_private_commit_bytes=" << maxPrivate << "\nmemory_samples=" << memorySamples
               << "\nmemory_period_updates=60\nmesh_budget=" << TerrainMeshBudget
               << "\ntiming_scope=host_wall_nested_generation\nkey_budget=" << TerrainKeyBudget << '\n';
        if (const auto stats = summarizeIntervals(intervals)) {
            report << "fps=" << stats->fps << "\nmean_ms=" << stats->meanMs << "\np50_ms=" << stats->p50Ms
                   << "\np95_ms=" << stats->p95Ms << "\np99_ms=" << stats->p99Ms << "\nmax_ms=" << stats->maxMs
                   << "\nlow_1_percent_fps=" << stats->low1Fps << '\n';
        }
        report.close();
        if (!report) {
            throw std::runtime_error("summary export");
        }
        std::cout << directory.string() << " | " << status << " | " << rows.size() << " frames | "
                  << shifts.size() << " shifts\n";
        result = std::string_view(status) == "completed" ? 0 : 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
    }
    loading.cancel();
    shutdownRenderer(renderer);
    glfwDestroyWindow(window);
    return result;
}
} // namespace

int main(int argc, char **argv) {
    bool hidden = false, vsync = true, hills = false, survey = false, scenarioSet = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--hidden" && !hidden) {
            hidden = true;
        } else if (arg == "--no-vsync" && vsync) {
            vsync = false;
        } else if (arg == "--scenario" && !scenarioSet && i + 1 < argc) {
            scenarioSet = true;
            const std::string_view name = argv[++i];
            if (name == "hills") {
                hills = true;
            } else if (name == "hollows") {
                survey = true;
            } else if (name != "flat") {
                std::cerr << "Invalid scenario\n";
                return 2;
            }
        } else {
            std::cerr << "Usage: exploration_benchmark [--hidden] [--no-vsync] [--scenario flat|hills|hollows]\n";
            return 2;
        }
    }
    if (!glfwInit()) {
        return 1;
    }
    const int result = run(hidden, vsync, hills, survey);
    glfwTerminate();
    return result;
}
