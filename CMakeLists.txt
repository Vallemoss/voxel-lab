# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

cmake_minimum_required(VERSION 3.26)
project(VoxelLab LANGUAGES C CXX)

# Language standards
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Tooling and local tests
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
include(CTest)
option(VOXEL_BUILD_GAME "Build the OpenGL application" ON)
option(VOXEL_ENABLE_MESH_EDIT_DEMO "Enable fixed-scene development edit keys" OFF)

add_library(voxel_stb STATIC external/stb/stb_image.cpp)
target_include_directories(voxel_stb PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external/stb")
add_library(voxel_atlas STATIC src/render/Atlas.cpp)
target_include_directories(voxel_atlas PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(voxel_atlas PUBLIC voxel_stb)
target_compile_options(voxel_atlas PRIVATE -Wall -Wextra -Wpedantic)

# Shared world data: no graphics dependency
add_library(voxel_world STATIC
    src/world/World.cpp
    src/world/WaterSimulation.cpp
    src/player/BlockEditing.cpp
    src/player/Collision.cpp
    src/player/PlayerBody.cpp
    src/player/PlayerMovement.cpp
    src/player/PlayerPhysics.cpp
    src/player/PlayerView.cpp
    src/player/PlayerTestScene.cpp
    src/player/Raycast.cpp
    src/render/SceneSpace.cpp
    src/world/WorldChanges.cpp
    src/world/Coordinates.cpp
    src/world/Chunk.cpp
    src/world/Region.cpp
)
target_include_directories(voxel_world PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_world PRIVATE -Wall -Wextra -Wpedantic)

# Seeded terrain sampling; no World allocation, graphics or mutable random state
add_library(voxel_terrain STATIC src/terrain/Terrain.cpp src/terrain/TerrainChunk.cpp src/terrain/Climate.cpp src/terrain/BiomeFields.cpp src/terrain/SurfaceSurvey.cpp src/terrain/NoiseFields.cpp src/terrain/LandscapeFields.cpp)
target_include_directories(voxel_terrain PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_terrain PRIVATE -Wall -Wextra -Wpedantic)

# Explicit active/inactive terrain ownership; graphics-independent lifecycle
add_library(voxel_terrain_regions STATIC src/terrain/TerrainRegions.cpp)
target_include_directories(voxel_terrain_regions PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_terrain_regions PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_terrain_regions PUBLIC voxel_terrain voxel_world)

# Bounded terrain construction and safe CPU spawn queries
add_library(voxel_terrain_scene STATIC src/terrain/TerrainScene.cpp)
target_include_directories(voxel_terrain_scene PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_terrain_scene PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_terrain_scene PUBLIC voxel_terrain voxel_world)

# Capture statistics and route data without graphics dependencies
add_library(voxel_exploration STATIC src/diagnostics/Exploration.cpp)
target_include_directories(voxel_exploration PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_exploration PRIVATE -Wall -Wextra -Wpedantic)

# Player-driven region selection and safe origin reset
add_library(voxel_terrain_stream STATIC src/terrain/TerrainStream.cpp)
target_compile_options(voxel_terrain_stream PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_terrain_stream PUBLIC voxel_terrain_regions voxel_terrain_scene)

# Inclusive geometry bounds, independent of graphics and physical collision rules
add_library(voxel_bounds STATIC src/render/Bounds.cpp)
target_include_directories(voxel_bounds PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_bounds PRIVATE -Wall -Wextra -Wpedantic)

# Conservative visibility data; no OpenGL or GLM dependency
add_library(voxel_visibility STATIC src/render/Frustum.cpp)
target_include_directories(voxel_visibility PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_visibility PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_visibility PUBLIC voxel_bounds)

# CPU surface extraction consumes world data, with no graphics dependency
add_library(voxel_surface STATIC src/render/Surface.cpp)
target_include_directories(voxel_surface PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_surface PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_surface PUBLIC voxel_world)

# CPU textured geometry consumes surface descriptors
add_library(voxel_mesh STATIC src/render/Mesh.cpp)
target_include_directories(voxel_mesh PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_mesh PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_mesh PUBLIC voxel_surface voxel_bounds)

# Deterministic benchmark-only World fixtures; independent of graphics
add_library(voxel_benchmark_scene STATIC src/diagnostics/BenchmarkScene.cpp)
target_include_directories(voxel_benchmark_scene PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_benchmark_scene PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_benchmark_scene PUBLIC voxel_world)

# Diagnostics data and formatting: independent of graphics
add_library(voxel_diagnostics STATIC src/diagnostics/SessionLog.cpp src/diagnostics/Performance.cpp src/diagnostics/StatsPanel.cpp src/diagnostics/DebugView.cpp)
target_link_libraries(voxel_diagnostics PUBLIC voxel_world)
target_include_directories(voxel_diagnostics PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_diagnostics PRIVATE -Wall -Wextra -Wpedantic)

# GPU timing sample association/export data, with no graphics dependency
add_library(voxel_gpu_timing STATIC src/diagnostics/GpuTiming.cpp)
target_include_directories(voxel_gpu_timing PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_gpu_timing PRIVATE -Wall -Wextra -Wpedantic)

# Capture protocol and report export, with no graphics dependency
add_library(voxel_benchmark STATIC src/diagnostics/Benchmark.cpp)
target_include_directories(voxel_benchmark PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_benchmark PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_benchmark PUBLIC voxel_diagnostics voxel_gpu_timing)

if(VOXEL_BUILD_GAME)
    # Installed dependencies: use the UCRT64 packages
    find_package(glfw3 3.3 CONFIG REQUIRED)
    find_package(glm CONFIG REQUIRED)

    # Vendored GLAD, compiled as C
    add_library(voxel_glad STATIC external/glad/src/gl.c)
    target_include_directories(voxel_glad PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include")

    # Vendored PNG decoder, implemented in one translation unit

    # Build context is explicitly a configuration-time snapshot
    set(VOXEL_SOURCE_REVISION "unavailable")
    set(VOXEL_SOURCE_TREE "unavailable")
    find_package(Git QUIET)
    if(GIT_FOUND)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}" rev-parse --show-toplevel
            RESULT_VARIABLE VOXEL_ROOT_STATUS OUTPUT_VARIABLE VOXEL_GIT_ROOT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(VOXEL_ROOT_STATUS EQUAL 0 AND VOXEL_GIT_ROOT STREQUAL CMAKE_CURRENT_SOURCE_DIR)
            execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}" rev-parse HEAD
                RESULT_VARIABLE VOXEL_REV_STATUS OUTPUT_VARIABLE VOXEL_REV OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
            execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}" status --porcelain=v1
                RESULT_VARIABLE VOXEL_TREE_STATUS OUTPUT_VARIABLE VOXEL_TREE OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
            if(VOXEL_REV_STATUS EQUAL 0 AND VOXEL_TREE_STATUS EQUAL 0)
                set(VOXEL_SOURCE_REVISION "${VOXEL_REV}")
                if(VOXEL_TREE STREQUAL "")
                    set(VOXEL_SOURCE_TREE "clean")
                else()
                    set(VOXEL_SOURCE_TREE "dirty")
                endif()
            endif()
        endif()
    endif()
    configure_file(src/diagnostics/BuildInfo.hpp.in generated/BuildInfo.hpp @ONLY)

    # Game executable
    add_executable(voxel
        main.cpp
        src/render/StatsOverlay.cpp
        src/app/Camera.cpp
        src/app/Input.cpp
        src/app/TerrainLoading.cpp
        src/render/Renderer.cpp
        src/diagnostics/RenderBenchmark.cpp
        src/diagnostics/GpuTimer.cpp
    )
    if(VOXEL_ENABLE_MESH_EDIT_DEMO)
        target_sources(voxel PRIVATE src/app/MeshEditDemo.cpp)
        target_compile_definitions(voxel PRIVATE VOXEL_ENABLE_MESH_EDIT_DEMO)
    endif()
    target_include_directories(voxel PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_compile_definitions(voxel PRIVATE GLFW_INCLUDE_NONE)
    target_compile_options(voxel PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(voxel PRIVATE voxel_atlas voxel_persistence voxel_terrain_stream voxel_world voxel_mesh voxel_visibility voxel_diagnostics voxel_benchmark voxel_benchmark_scene voxel_glad voxel_stb glfw glm::glm)

    add_executable(exploration_benchmark src/diagnostics/ExplorationRun.cpp
        src/app/Camera.cpp src/app/TerrainLoading.cpp src/render/Renderer.cpp)
    target_include_directories(exploration_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_compile_definitions(exploration_benchmark PRIVATE GLFW_INCLUDE_NONE)
    target_compile_options(exploration_benchmark PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(exploration_benchmark PRIVATE voxel_atlas voxel_exploration voxel_terrain_stream voxel_mesh
        voxel_visibility voxel_diagnostics voxel_glad voxel_stb glfw glm::glm)
    if(WIN32)
        target_link_libraries(exploration_benchmark PRIVATE psapi)
    endif()

    # Opt-in integration test: requires a desktop OpenGL context and the project's assets.
    if(BUILD_TESTING)
        add_executable(terrain_gpu_tests EXCLUDE_FROM_ALL
            tests/gpu/terrain_gpu_tests.cpp
            src/render/StatsOverlay.cpp
            src/app/Camera.cpp
            src/app/TerrainLoading.cpp
            src/render/Renderer.cpp
        )
        target_include_directories(terrain_gpu_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
        target_compile_definitions(terrain_gpu_tests PRIVATE GLFW_INCLUDE_NONE)
        target_compile_options(terrain_gpu_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_link_libraries(terrain_gpu_tests PRIVATE voxel_atlas voxel_persistence voxel_terrain_stream voxel_mesh
            voxel_visibility voxel_diagnostics voxel_glad voxel_stb glfw glm::glm)
    endif()
endif()

# Data tests: keep assert active even when Release defines NDEBUG

# Headless meshing benchmark. Wall time is observational, never a test threshold.
add_executable(mesh_benchmark EXCLUDE_FROM_ALL tools/mesh_benchmark.cpp)
target_link_libraries(mesh_benchmark PRIVATE voxel_mesh voxel_terrain_regions)
target_compile_options(mesh_benchmark PRIVATE -Wall -Wextra -Wpedantic)

# Keep the comparison tool independent of the single-threaded gameplay path.
if(BUILD_TESTING)
    find_package(Threads REQUIRED)
    add_executable(mesh_worker_benchmark tools/mesh_worker_benchmark.cpp)
    target_compile_options(mesh_worker_benchmark PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(mesh_worker_benchmark PRIVATE voxel_mesh voxel_terrain_regions Threads::Threads)
    add_test(NAME mesh_worker_equivalence COMMAND mesh_worker_benchmark --check)
    set_tests_properties(mesh_worker_equivalence PROPERTIES TIMEOUT 30)
endif()

if(BUILD_TESTING)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)

    endif()
endif()

add_executable(terrain_benchmark EXCLUDE_FROM_ALL tools/terrain_benchmark.cpp)
target_link_libraries(terrain_benchmark PRIVATE voxel_mesh voxel_terrain_regions)
target_compile_options(terrain_benchmark PRIVATE -Wall -Wextra -Wpedantic)

add_library(voxel_persistence STATIC src/persistence/Save.cpp src/persistence/SaveFile.cpp src/persistence/SaveCapture.cpp src/persistence/SaveRestore.cpp)
target_link_libraries(voxel_persistence PUBLIC voxel_terrain_stream)
target_compile_options(voxel_persistence PRIVATE -Wall -Wextra -Wpedantic)

add_executable(save_benchmark EXCLUDE_FROM_ALL tools/save_benchmark.cpp)
target_link_libraries(save_benchmark PRIVATE voxel_persistence)
target_compile_options(save_benchmark PRIVATE -Wall -Wextra -Wpedantic)

if(BUILD_TESTING AND Python3_Interpreter_FOUND)

endif()

if(BUILD_TESTING)
 add_executable(atlas_tests tests/render/atlas_decode_tests.cpp)
 target_link_libraries(atlas_tests PRIVATE voxel_atlas voxel_mesh)
 target_compile_options(atlas_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME atlas_data COMMAND atlas_tests "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

add_executable(signed_generation_benchmark tools/signed_generation_benchmark.cpp)
target_link_libraries(signed_generation_benchmark PRIVATE voxel_terrain)

add_library(voxel_horizon STATIC src/render/HorizonMesh.cpp src/render/HorizonCache.cpp src/render/CaveHorizon.cpp src/render/ExactColumnMesh.cpp)
target_include_directories(voxel_horizon PUBLIC src)
target_link_libraries(voxel_horizon PUBLIC voxel_terrain voxel_bounds voxel_world voxel_terrain_regions)
target_compile_options(voxel_horizon PRIVATE -Wall -Wextra -Wpedantic)

if(TARGET voxel)
 target_sources(voxel PRIVATE src/render/HorizonRenderer.cpp)
 target_link_libraries(voxel PRIVATE voxel_horizon)
endif()

if(TARGET exploration_benchmark)
 target_sources(exploration_benchmark PRIVATE src/render/HorizonRenderer.cpp)
 target_link_libraries(exploration_benchmark PRIVATE voxel_horizon)
endif()

if(TARGET terrain_gpu_tests)
 target_sources(terrain_gpu_tests PRIVATE src/render/HorizonRenderer.cpp)
 target_link_libraries(terrain_gpu_tests PRIVATE voxel_horizon)
endif()

if(VOXEL_BUILD_GAME)
 add_executable(wide_world_benchmark tools/wide_world_benchmark.cpp src/app/Camera.cpp src/render/Renderer.cpp src/render/HorizonRenderer.cpp)
 target_include_directories(wide_world_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
 target_compile_definitions(wide_world_benchmark PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(wide_world_benchmark PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(wide_world_benchmark PRIVATE voxel_horizon voxel_atlas voxel_terrain_stream voxel_mesh voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
 if(WIN32)
  target_link_libraries(wide_world_benchmark PRIVATE psapi)
 endif()
endif()

if(BUILD_TESTING)
 add_subdirectory(tests)
endif()

add_executable(terrain_probe tools/terrain_probe.cpp)
target_link_libraries(terrain_probe PRIVATE voxel_terrain)
target_compile_options(terrain_probe PRIVATE -Wall -Wextra -Wpedantic)

# Exact visual columns keep underground geometry independent of the physical Y window.
add_library(voxel_terrain_visual STATIC src/render/TerrainVisual.cpp src/render/NativeWorker.cpp)
target_include_directories(voxel_terrain_visual PUBLIC src)
target_link_libraries(voxel_terrain_visual PUBLIC voxel_terrain_regions voxel_mesh)
target_compile_options(voxel_terrain_visual PRIVATE -Wall -Wextra -Wpedantic)
foreach(target voxel exploration_benchmark terrain_gpu_tests wide_world_benchmark)
 if(TARGET ${target})
  target_sources(${target} PRIVATE src/render/VolumeRenderer.cpp)
  target_link_libraries(${target} PRIVATE voxel_terrain_visual)
 endif()
endforeach()
if(TARGET voxel_render_tests)
 target_link_libraries(voxel_render_tests PRIVATE voxel_terrain_visual)
endif()

if(VOXEL_BUILD_GAME)
 add_executable(underground_benchmark tools/underground_benchmark.cpp src/app/Camera.cpp src/render/Renderer.cpp src/render/HorizonRenderer.cpp src/render/VolumeRenderer.cpp)
 target_include_directories(underground_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
 target_compile_definitions(underground_benchmark PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(underground_benchmark PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(underground_benchmark PRIVATE voxel_terrain_visual voxel_horizon voxel_atlas voxel_terrain_stream voxel_mesh voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
endif()

# CPU model construction remains testable without an OpenGL context.
add_library(voxel_features STATIC src/render/SurfaceFeatures.cpp)
target_link_libraries(voxel_features PUBLIC voxel_horizon voxel_world voxel_terrain_visual)
target_compile_options(voxel_features PRIVATE -Wall -Wextra -Wpedantic)
foreach(target voxel exploration_benchmark terrain_gpu_tests wide_world_benchmark underground_benchmark)
 if(TARGET ${target})
  target_sources(${target} PRIVATE src/render/FeatureRenderer.cpp)
  target_link_libraries(${target} PRIVATE voxel_features)
 endif()
endforeach()
if(TARGET voxel_render_tests)
 target_link_libraries(voxel_render_tests PRIVATE voxel_features)
endif()

target_sources(voxel_terrain_visual PRIVATE src/render/FluidSurface.cpp)
foreach(target voxel exploration_benchmark terrain_gpu_tests wide_world_benchmark underground_benchmark)
 if(TARGET ${target})
  target_sources(${target} PRIVATE src/render/FluidRenderer.cpp)
 endif()
endforeach()

target_sources(voxel_features PRIVATE src/render/SkylightCache.cpp src/render/WaterEffects.cpp src/render/RoofWorker.cpp)
foreach(target voxel exploration_benchmark terrain_gpu_tests wide_world_benchmark underground_benchmark)
 if(TARGET ${target})
  target_sources(${target} PRIVATE src/render/WaterEffectRenderer.cpp)
 endif()
endforeach()

add_executable(surface_survey tools/surface_survey.cpp)
target_link_libraries(surface_survey PRIVATE voxel_terrain)

if(VOXEL_BUILD_GAME)
 add_executable(surface_features_benchmark tools/surface_features_benchmark.cpp
  src/app/Camera.cpp src/render/Renderer.cpp src/render/HorizonRenderer.cpp
  src/render/VolumeRenderer.cpp src/render/FeatureRenderer.cpp src/render/FluidRenderer.cpp
  src/render/WaterEffectRenderer.cpp)
 target_include_directories(surface_features_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
 target_compile_definitions(surface_features_benchmark PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(surface_features_benchmark PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(surface_features_benchmark PRIVATE voxel_features voxel_terrain_visual
  voxel_horizon voxel_atlas voxel_terrain_stream voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
endif()

if(VOXEL_BUILD_GAME)
 add_executable(streaming_probe tools/streaming_probe.cpp src/app/Camera.cpp
  src/render/Renderer.cpp src/render/HorizonRenderer.cpp src/render/VolumeRenderer.cpp
  src/render/FeatureRenderer.cpp src/render/FluidRenderer.cpp src/render/WaterEffectRenderer.cpp)
 target_include_directories(streaming_probe PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
 target_compile_definitions(streaming_probe PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(streaming_probe PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(streaming_probe PRIVATE voxel_features voxel_terrain_visual voxel_horizon voxel_atlas voxel_terrain_stream voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
endif()

add_executable(terrain_range_benchmark tools/terrain_range_benchmark.cpp)
target_link_libraries(terrain_range_benchmark PRIVATE voxel_terrain)
target_compile_options(terrain_range_benchmark PRIVATE -UNDEBUG)

if(VOXEL_BUILD_GAME)
 add_executable(runtime_benchmark tools/runtime_benchmark.cpp src/app/Camera.cpp src/app/TerrainLoading.cpp
  src/render/Renderer.cpp src/render/HorizonRenderer.cpp src/render/VolumeRenderer.cpp
  src/render/FeatureRenderer.cpp src/render/FluidRenderer.cpp src/render/WaterEffectRenderer.cpp)
 target_include_directories(runtime_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
 target_compile_definitions(runtime_benchmark PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(runtime_benchmark PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(runtime_benchmark PRIVATE voxel_features voxel_terrain_visual voxel_horizon voxel_atlas voxel_terrain_stream voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
endif()

find_package(Threads REQUIRED)
target_sources(voxel_horizon PRIVATE src/render/HorizonWorker.cpp)
target_link_libraries(voxel_horizon PUBLIC Threads::Threads)

if(VOXEL_BUILD_GAME)
 target_sources(voxel PRIVATE src/render/HotbarOverlay.cpp)
 if(TARGET terrain_gpu_tests)
  target_sources(terrain_gpu_tests PRIVATE src/render/HotbarOverlay.cpp)
 endif()
endif()

if(VOXEL_BUILD_GAME AND BUILD_TESTING)
 add_executable(hud_gpu_tests EXCLUDE_FROM_ALL tests/gpu/hud_gpu_tests.cpp src/render/HotbarOverlay.cpp src/render/StatsOverlay.cpp)
 target_compile_definitions(hud_gpu_tests PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(hud_gpu_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(hud_gpu_tests PRIVATE voxel_atlas voxel_glad voxel_diagnostics glfw)
endif()

target_sources(voxel_world PRIVATE src/render/TorchGeometry.cpp src/render/TorchSmoke.cpp)
if(VOXEL_BUILD_GAME)
 target_sources(voxel PRIVATE src/render/TorchRenderer.cpp)
endif()

target_sources(voxel_world PRIVATE src/render/LightVolume.cpp)

if(VOXEL_BUILD_GAME)
 target_sources(voxel PRIVATE src/render/LocalLighting.cpp src/render/StaticLighting.cpp)
endif()

if(VOXEL_BUILD_GAME AND BUILD_TESTING)
 add_executable(torch_gpu_tests EXCLUDE_FROM_ALL tests/gpu/torch_gpu_tests.cpp tests/gpu/water_visibility.cpp tests/gpu/skylight_retention.cpp tests/gpu/static_lighting.cpp tests/gpu/edit_coverage.cpp tests/gpu/lighting_continuity.cpp tests/gpu/cave_readability.cpp src/app/Camera.cpp
  src/render/Renderer.cpp src/render/HorizonRenderer.cpp src/render/VolumeRenderer.cpp
  src/render/FeatureRenderer.cpp src/render/FluidRenderer.cpp src/render/WaterEffectRenderer.cpp
  src/render/TorchRenderer.cpp src/render/HotbarOverlay.cpp src/render/LocalLighting.cpp src/render/StaticLighting.cpp)
 target_compile_definitions(torch_gpu_tests PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(torch_gpu_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(torch_gpu_tests PRIVATE voxel_features voxel_terrain_visual voxel_horizon voxel_atlas
  voxel_terrain_stream voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
endif()

target_sources(voxel_world PRIVATE src/world/TorchSupport.cpp)
if(VOXEL_BUILD_GAME)
 add_executable(lighting_benchmark EXCLUDE_FROM_ALL tools/lighting_benchmark.cpp src/render/LocalLighting.cpp)
 target_compile_definitions(lighting_benchmark PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(lighting_benchmark PRIVATE -Wall -Wextra -Wpedantic)
 target_link_libraries(lighting_benchmark PRIVATE voxel_features voxel_terrain_visual voxel_horizon voxel_atlas
  voxel_terrain_stream voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
endif()

if(TARGET runtime_benchmark)
 target_sources(runtime_benchmark PRIVATE src/render/LocalLighting.cpp src/render/StaticLighting.cpp src/render/TorchRenderer.cpp)
endif()
target_sources(voxel_terrain PRIVATE src/terrain/LandformSurvey.cpp)
add_executable(landform_survey tools/landform_survey.cpp)
target_link_libraries(landform_survey PRIVATE voxel_terrain)

target_sources(voxel_terrain PRIVATE src/terrain/GeologyFields.cpp)

target_sources(voxel_terrain PRIVATE src/terrain/GeologySoil.cpp)
add_executable(geology_survey tools/geology_survey.cpp)
target_link_libraries(geology_survey PRIVATE voxel_terrain)

target_sources(voxel_terrain PRIVATE src/terrain/GeologyHabitat.cpp)

if(VOXEL_BUILD_GAME)
 add_executable(geology_scene_probe EXCLUDE_FROM_ALL tools/geology_scene_probe.cpp src/app/Camera.cpp
  src/render/Renderer.cpp src/render/HorizonRenderer.cpp src/render/VolumeRenderer.cpp
  src/render/FeatureRenderer.cpp src/render/FluidRenderer.cpp src/render/WaterEffectRenderer.cpp src/render/LocalLighting.cpp)
 target_include_directories(geology_scene_probe PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
 target_compile_definitions(geology_scene_probe PRIVATE GLFW_INCLUDE_NONE)
 target_compile_options(geology_scene_probe PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 target_link_libraries(geology_scene_probe PRIVATE voxel_features voxel_terrain_visual voxel_horizon voxel_atlas
  voxel_terrain_stream voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm)
endif()

# Explicit reproducible CPU throughput probe; excluded from ordinary builds.
add_executable(exact_columns_benchmark EXCLUDE_FROM_ALL tools/exact_columns_benchmark.cpp)
target_link_libraries(exact_columns_benchmark PRIVATE voxel_horizon)
target_compile_options(exact_columns_benchmark PRIVATE -Wall -Wextra -Wpedantic)
