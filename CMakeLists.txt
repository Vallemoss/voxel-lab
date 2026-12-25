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
add_library(voxel_terrain STATIC src/terrain/Terrain.cpp src/terrain/TerrainChunk.cpp src/terrain/Climate.cpp)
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
add_library(voxel_diagnostics STATIC src/diagnostics/Performance.cpp src/diagnostics/StatsPanel.cpp src/diagnostics/DebugView.cpp)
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
            tests/terrain_gpu_tests.cpp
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
if(BUILD_TESTING)
    add_executable(world_tests tests/world_tests.cpp)
    target_compile_options(world_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(world_tests PRIVATE voxel_world)
    add_test(NAME world_data COMMAND world_tests)

    add_executable(chunk_tests tests/chunk_tests.cpp)
    target_compile_options(chunk_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(chunk_tests PRIVATE voxel_world)
    add_test(NAME chunk_data COMMAND chunk_tests)

    add_executable(performance_tests tests/performance_tests.cpp)
    target_compile_options(performance_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(performance_tests PRIVATE voxel_diagnostics)
    add_test(NAME performance_data COMMAND performance_tests)

    add_executable(surface_tests tests/surface_tests.cpp)
    target_compile_options(surface_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(surface_tests PRIVATE voxel_surface)
    add_test(NAME surface_data COMMAND surface_tests)

    add_executable(mesh_tests tests/mesh_tests.cpp)
    target_compile_options(mesh_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(mesh_tests PRIVATE voxel_mesh)
    add_test(NAME mesh_data COMMAND mesh_tests)
    add_executable(world_changes_tests tests/world_changes_tests.cpp)
    target_compile_options(world_changes_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(world_changes_tests PRIVATE voxel_mesh)
    add_test(NAME world_changes_data COMMAND world_changes_tests)
    add_executable(raycast_tests tests/raycast_tests.cpp)
    target_compile_options(raycast_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(raycast_tests PRIVATE voxel_world)
    add_test(NAME raycast_data COMMAND raycast_tests)
    add_executable(editing_tests tests/editing_tests.cpp)
    target_compile_options(editing_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(editing_tests PRIVATE voxel_world)
    add_test(NAME editing_data COMMAND editing_tests)
    add_executable(collision_tests tests/collision_tests.cpp)
    target_compile_options(collision_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(collision_tests PRIVATE voxel_world)
    add_test(NAME collision_data COMMAND collision_tests)
    set_tests_properties(collision_data PROPERTIES TIMEOUT 30)
    add_executable(movement_tests tests/movement_tests.cpp)
    target_compile_options(movement_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(movement_tests PRIVATE voxel_world)
    add_test(NAME movement_data COMMAND movement_tests)
    set_tests_properties(movement_data PROPERTIES TIMEOUT 30)
    add_executable(player_editing_tests tests/player_editing_tests.cpp)
    target_compile_options(player_editing_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(player_editing_tests PRIVATE voxel_world)
    add_test(NAME player_editing_data COMMAND player_editing_tests)
    set_tests_properties(player_editing_data PROPERTIES TIMEOUT 30)
    add_executable(physics_tests tests/physics_tests.cpp)
    target_compile_options(physics_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(physics_tests PRIVATE voxel_world)
    add_test(NAME physics_data COMMAND physics_tests)
    set_tests_properties(physics_data PROPERTIES TIMEOUT 30)

    add_executable(player_scene_tests tests/player_scene_tests.cpp)
    target_compile_options(player_scene_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(player_scene_tests PRIVATE voxel_mesh)
    add_test(NAME player_scene_data COMMAND player_scene_tests)
    set_tests_properties(player_scene_data PROPERTIES TIMEOUT 30)
    add_executable(view_tests tests/view_tests.cpp)
    target_compile_options(view_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(view_tests PRIVATE voxel_world)
    add_test(NAME view_data COMMAND view_tests)
    set_tests_properties(view_data PROPERTIES TIMEOUT 30)
    add_executable(bounds_tests tests/bounds_tests.cpp)
    target_compile_options(bounds_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(bounds_tests PRIVATE voxel_mesh)
    add_test(NAME bounds_data COMMAND bounds_tests)
    set_tests_properties(bounds_data PROPERTIES TIMEOUT 30)

    add_executable(benchmark_tests tests/benchmark_tests.cpp)
    target_compile_options(benchmark_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(benchmark_tests PRIVATE voxel_benchmark)
    add_test(NAME benchmark_data COMMAND benchmark_tests)
    set_tests_properties(benchmark_data PROPERTIES TIMEOUT 30)
    add_executable(frustum_tests tests/frustum_tests.cpp)
    target_compile_options(frustum_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(frustum_tests PRIVATE voxel_visibility)
    add_test(NAME frustum_data COMMAND frustum_tests)
    set_tests_properties(frustum_data PROPERTIES TIMEOUT 30)
    add_executable(benchmark_scene_tests tests/benchmark_scene_tests.cpp)
    target_compile_options(benchmark_scene_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(benchmark_scene_tests PRIVATE voxel_benchmark_scene voxel_mesh)
    add_test(NAME benchmark_scene_data COMMAND benchmark_scene_tests)
    set_tests_properties(benchmark_scene_data PROPERTIES TIMEOUT 30)
    add_executable(gpu_timing_tests tests/gpu_timing_tests.cpp)
    target_compile_options(gpu_timing_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(gpu_timing_tests PRIVATE voxel_gpu_timing)
    add_test(NAME gpu_timing_data COMMAND gpu_timing_tests)
    set_tests_properties(gpu_timing_data PROPERTIES TIMEOUT 30)
    add_executable(host_timing_tests tests/host_timing_tests.cpp)
    target_compile_options(host_timing_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(host_timing_tests PRIVATE voxel_benchmark)
    add_test(NAME host_timing_data COMMAND host_timing_tests)
    set_tests_properties(host_timing_data PROPERTIES TIMEOUT 30)
    add_executable(terrain_tests tests/terrain_tests.cpp)
    target_compile_options(terrain_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(terrain_tests PRIVATE voxel_terrain)
    add_test(NAME terrain_data COMMAND terrain_tests)
    set_tests_properties(terrain_data PROPERTIES TIMEOUT 30)
    add_executable(terrain_scene_tests tests/terrain_scene_tests.cpp)
    target_compile_options(terrain_scene_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(terrain_scene_tests PRIVATE voxel_terrain_scene voxel_mesh)
    add_test(NAME terrain_scene_data COMMAND terrain_scene_tests)
    set_tests_properties(terrain_scene_data PROPERTIES TIMEOUT 30)
    add_executable(terrain_chunk_tests tests/terrain_chunk_tests.cpp)
    target_compile_options(terrain_chunk_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(terrain_chunk_tests PRIVATE voxel_terrain voxel_world)
    add_test(NAME terrain_chunk_data COMMAND terrain_chunk_tests)
    set_tests_properties(terrain_chunk_data PROPERTIES TIMEOUT 30)

    add_executable(terrain_regions_tests tests/terrain_regions_tests.cpp)
    target_compile_options(terrain_regions_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(terrain_regions_tests PRIVATE voxel_terrain_regions voxel_mesh)
    add_test(NAME terrain_regions_data COMMAND terrain_regions_tests)
    set_tests_properties(terrain_regions_data PROPERTIES TIMEOUT 30)

    add_executable(terrain_stream_tests tests/terrain_stream_tests.cpp)
    target_compile_options(terrain_stream_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(terrain_stream_tests PRIVATE voxel_terrain_stream voxel_mesh)
    add_test(NAME terrain_stream_data COMMAND terrain_stream_tests)
    set_tests_properties(terrain_stream_data PROPERTIES TIMEOUT 30)

    add_executable(terrain_transition_tests tests/terrain_transition_tests.cpp)
    target_compile_options(terrain_transition_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(terrain_transition_tests PRIVATE voxel_terrain_stream)
    add_test(NAME terrain_transition_data COMMAND terrain_transition_tests)
    set_tests_properties(terrain_transition_data PROPERTIES TIMEOUT 30)

    add_executable(exploration_tests tests/exploration_tests.cpp)
    target_compile_options(exploration_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(exploration_tests PRIVATE voxel_exploration)
    add_test(NAME exploration_data COMMAND exploration_tests)
endif()

# Headless meshing benchmark. Wall time is observational, never a test threshold.
add_executable(mesh_benchmark EXCLUDE_FROM_ALL tools/mesh_benchmark.cpp)
target_link_libraries(mesh_benchmark PRIVATE voxel_mesh voxel_terrain_regions)
target_compile_options(mesh_benchmark PRIVATE -Wall -Wextra -Wpedantic)
if(BUILD_TESTING)
    add_executable(surface_reference_tests tests/surface_reference_tests.cpp)
    target_link_libraries(surface_reference_tests PRIVATE voxel_surface)
    target_compile_options(surface_reference_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME surface_reference COMMAND surface_reference_tests)
endif()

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
        add_test(NAME exploration_comparison COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_exploration_tests.py")
    endif()
endif()

if(BUILD_TESTING)
    add_executable(stats_panel_tests tests/stats_panel_tests.cpp)
    target_compile_options(stats_panel_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(stats_panel_tests PRIVATE voxel_diagnostics)
    add_test(NAME stats_panel_data COMMAND stats_panel_tests)
endif()

add_executable(terrain_benchmark EXCLUDE_FROM_ALL tools/terrain_benchmark.cpp)
target_link_libraries(terrain_benchmark PRIVATE voxel_mesh voxel_terrain_regions)
target_compile_options(terrain_benchmark PRIVATE -Wall -Wextra -Wpedantic)

if(BUILD_TESTING)
    add_executable(uplands_tests tests/uplands_tests.cpp)
    target_compile_options(uplands_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(uplands_tests PRIVATE voxel_terrain_stream voxel_benchmark)
    add_test(NAME uplands_data COMMAND uplands_tests)
    set_tests_properties(uplands_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(strata_tests tests/strata_tests.cpp)
    target_compile_options(strata_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(strata_tests PRIVATE voxel_terrain_stream voxel_mesh)
    add_test(NAME strata_data COMMAND strata_tests)
    set_tests_properties(strata_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(hollows_tests tests/hollows_tests.cpp)
    target_compile_options(hollows_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(hollows_tests PRIVATE voxel_terrain_stream voxel_benchmark)
    add_test(NAME hollows_data COMMAND hollows_tests)
    set_tests_properties(hollows_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(terrain_column_tests tests/terrain_column_tests.cpp)
    target_compile_options(terrain_column_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(terrain_column_tests PRIVATE voxel_terrain_stream)
    add_test(NAME terrain_column_data COMMAND terrain_column_tests)
    set_tests_properties(terrain_column_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(survey_tests tests/survey_tests.cpp)
    target_compile_options(survey_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(survey_tests PRIVATE voxel_terrain_stream voxel_exploration)
    add_test(NAME survey_data COMMAND survey_tests)
    set_tests_properties(survey_data PROPERTIES TIMEOUT 45)
endif()

add_library(voxel_persistence STATIC src/persistence/Save.cpp src/persistence/SaveFile.cpp src/persistence/SaveCapture.cpp src/persistence/SaveRestore.cpp)
target_link_libraries(voxel_persistence PUBLIC voxel_terrain_stream)
target_compile_options(voxel_persistence PRIVATE -Wall -Wextra -Wpedantic)

if(BUILD_TESTING)
    add_executable(checkpoint_58_tests tests/checkpoint_58_tests.cpp)
    target_compile_options(checkpoint_58_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_58_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_58_data COMMAND checkpoint_58_tests)
    set_tests_properties(checkpoint_58_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_59_tests tests/checkpoint_59_tests.cpp)
    target_compile_options(checkpoint_59_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_59_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_59_data COMMAND checkpoint_59_tests)
    set_tests_properties(checkpoint_59_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_60_tests tests/checkpoint_60_tests.cpp)
    target_compile_options(checkpoint_60_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_60_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_60_data COMMAND checkpoint_60_tests)
    set_tests_properties(checkpoint_60_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_61_tests tests/checkpoint_61_tests.cpp)
    target_compile_options(checkpoint_61_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_61_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_61_data COMMAND checkpoint_61_tests)
    set_tests_properties(checkpoint_61_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_62_tests tests/checkpoint_62_tests.cpp)
    target_compile_options(checkpoint_62_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_62_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_62_data COMMAND checkpoint_62_tests)
    set_tests_properties(checkpoint_62_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_63_tests tests/checkpoint_63_tests.cpp)
    target_compile_options(checkpoint_63_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_63_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_63_data COMMAND checkpoint_63_tests)
    set_tests_properties(checkpoint_63_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_64_tests tests/checkpoint_64_tests.cpp)
    target_compile_options(checkpoint_64_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_64_tests PRIVATE voxel_persistence voxel_benchmark)
    add_test(NAME checkpoint_64_data COMMAND checkpoint_64_tests)
    set_tests_properties(checkpoint_64_data PROPERTIES TIMEOUT 45)
endif()

add_executable(save_benchmark EXCLUDE_FROM_ALL tools/save_benchmark.cpp)
target_link_libraries(save_benchmark PRIVATE voxel_persistence)
target_compile_options(save_benchmark PRIVATE -Wall -Wextra -Wpedantic)

if(BUILD_TESTING)
    add_executable(checkpoint_65_tests tests/checkpoint_65_tests.cpp)
    target_compile_options(checkpoint_65_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_65_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_65_data COMMAND checkpoint_65_tests)
    set_tests_properties(checkpoint_65_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_66_tests tests/checkpoint_66_tests.cpp)
    target_compile_options(checkpoint_66_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_66_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_66_data COMMAND checkpoint_66_tests)
    set_tests_properties(checkpoint_66_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_67_tests tests/checkpoint_67_tests.cpp)
    target_compile_options(checkpoint_67_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_67_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_67_data COMMAND checkpoint_67_tests)
    set_tests_properties(checkpoint_67_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_69_tests tests/checkpoint_69_tests.cpp)
    target_compile_options(checkpoint_69_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_69_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_69_data COMMAND checkpoint_69_tests)
    set_tests_properties(checkpoint_69_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME texture_assets COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/texture_asset_tests.py)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_70_tests tests/checkpoint_70_tests.cpp)
    target_compile_options(checkpoint_70_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_70_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_70_data COMMAND checkpoint_70_tests)
    set_tests_properties(checkpoint_70_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_71_tests tests/checkpoint_71_tests.cpp)
    target_compile_options(checkpoint_71_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_71_tests PRIVATE voxel_persistence voxel_mesh)
    add_test(NAME checkpoint_71_data COMMAND checkpoint_71_tests)
    set_tests_properties(checkpoint_71_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_72_tests tests/checkpoint_72_tests.cpp)
    target_compile_options(checkpoint_72_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_72_tests PRIVATE voxel_persistence voxel_mesh)
    add_test(NAME checkpoint_72_data COMMAND checkpoint_72_tests)
    set_tests_properties(checkpoint_72_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_73_tests tests/checkpoint_73_tests.cpp)
    target_compile_options(checkpoint_73_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_73_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_73_data COMMAND checkpoint_73_tests)
    set_tests_properties(checkpoint_73_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_74_tests tests/checkpoint_74_tests.cpp)
    target_compile_options(checkpoint_74_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_74_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_74_data COMMAND checkpoint_74_tests)
    set_tests_properties(checkpoint_74_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_75_tests tests/checkpoint_75_tests.cpp)
    target_compile_options(checkpoint_75_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_75_tests PRIVATE voxel_persistence voxel_diagnostics)
    add_test(NAME checkpoint_75_data COMMAND checkpoint_75_tests)
    set_tests_properties(checkpoint_75_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_76_tests tests/checkpoint_76_tests.cpp)
    target_compile_options(checkpoint_76_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_76_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_76_data COMMAND checkpoint_76_tests)
    set_tests_properties(checkpoint_76_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_77_tests tests/checkpoint_77_tests.cpp)
    target_compile_options(checkpoint_77_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_77_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_77_data COMMAND checkpoint_77_tests)
    set_tests_properties(checkpoint_77_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(checkpoint_78_tests tests/checkpoint_78_tests.cpp)
    target_compile_options(checkpoint_78_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(checkpoint_78_tests PRIVATE voxel_persistence)
    add_test(NAME checkpoint_78_data COMMAND checkpoint_78_tests)
    set_tests_properties(checkpoint_78_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
    add_executable(texture_quality_tests tests/texture_quality_tests.cpp)
    target_compile_options(texture_quality_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(texture_quality_tests PRIVATE voxel_benchmark)
    add_test(NAME texture_quality_data COMMAND texture_quality_tests)
    set_tests_properties(texture_quality_data PROPERTIES TIMEOUT 45)
endif()

if(BUILD_TESTING)
 add_executable(atlas_tests tests/atlas_tests.cpp)
 target_link_libraries(atlas_tests PRIVATE voxel_atlas voxel_mesh)
 target_compile_options(atlas_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME atlas_data COMMAND atlas_tests "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

if(BUILD_TESTING)
 add_executable(checkpoint_79_tests tests/checkpoint_79_tests.cpp)
 target_link_libraries(checkpoint_79_tests PRIVATE voxel_terrain)
 target_compile_options(checkpoint_79_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_79_data COMMAND checkpoint_79_tests)
endif()

if(BUILD_TESTING)
 add_executable(checkpoint_80_tests tests/checkpoint_80_tests.cpp)
 target_link_libraries(checkpoint_80_tests PRIVATE voxel_terrain voxel_world)
 target_compile_options(checkpoint_80_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_80_data COMMAND checkpoint_80_tests)
endif()

add_executable(signed_generation_benchmark tools/signed_generation_benchmark.cpp)
target_link_libraries(signed_generation_benchmark PRIVATE voxel_terrain)

if(BUILD_TESTING)
 add_executable(checkpoint_81_tests tests/checkpoint_81_tests.cpp)
 target_link_libraries(checkpoint_81_tests PRIVATE voxel_persistence)
 target_compile_options(checkpoint_81_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_81_data COMMAND checkpoint_81_tests)
endif()

if(BUILD_TESTING)
 add_executable(checkpoint_82_tests tests/checkpoint_82_tests.cpp)
 target_link_libraries(checkpoint_82_tests PRIVATE voxel_persistence voxel_terrain_stream)
 target_compile_options(checkpoint_82_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_82_data COMMAND checkpoint_82_tests)
endif()

add_library(voxel_horizon STATIC src/render/HorizonMesh.cpp src/render/HorizonCache.cpp)
target_include_directories(voxel_horizon PUBLIC src)
target_link_libraries(voxel_horizon PUBLIC voxel_terrain voxel_bounds voxel_world voxel_terrain_regions)
target_compile_options(voxel_horizon PRIVATE -Wall -Wextra -Wpedantic)

if(BUILD_TESTING)
 add_executable(checkpoint_83_tests tests/checkpoint_83_tests.cpp)
 target_link_libraries(checkpoint_83_tests PRIVATE voxel_horizon)
 target_compile_options(checkpoint_83_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_83_data COMMAND checkpoint_83_tests)
endif()

if(BUILD_TESTING)
 add_executable(checkpoint_84_tests tests/checkpoint_84_tests.cpp)
 target_link_libraries(checkpoint_84_tests PRIVATE voxel_horizon)
 target_compile_options(checkpoint_84_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_84_data COMMAND checkpoint_84_tests)
endif()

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

if(BUILD_TESTING)
 add_executable(checkpoint_85_tests tests/checkpoint_85_tests.cpp)
 target_link_libraries(checkpoint_85_tests PRIVATE voxel_benchmark)
 target_compile_options(checkpoint_85_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_85_data COMMAND checkpoint_85_tests)
endif()

if(BUILD_TESTING)
 add_executable(checkpoint_86_tests tests/checkpoint_86_tests.cpp)
 target_link_libraries(checkpoint_86_tests PRIVATE voxel_horizon)
 target_compile_options(checkpoint_86_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_86_data COMMAND checkpoint_86_tests)
endif()

if(BUILD_TESTING)
 add_executable(checkpoint_87_tests tests/checkpoint_87_tests.cpp)
 target_link_libraries(checkpoint_87_tests PRIVATE voxel_horizon voxel_diagnostics)
 target_compile_options(checkpoint_87_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_87_data COMMAND checkpoint_87_tests)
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
 add_executable(checkpoint_88_tests tests/checkpoint_88_tests.cpp)
 target_link_libraries(checkpoint_88_tests PRIVATE voxel_horizon)
 target_compile_options(checkpoint_88_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME checkpoint_88_data COMMAND checkpoint_88_tests)
endif()

if(BUILD_TESTING)
 add_executable(deep_excavation_tests tests/terrain/deep_excavation_tests.cpp)
 target_link_libraries(deep_excavation_tests PRIVATE voxel_persistence voxel_terrain_stream)
 target_compile_options(deep_excavation_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME deep_excavation_data COMMAND deep_excavation_tests)
endif()

if(BUILD_TESTING)
 add_executable(debug_view_tests tests/diagnostics/debug_view_tests.cpp)
 target_link_libraries(debug_view_tests PRIVATE voxel_diagnostics)
 target_compile_options(debug_view_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
 add_test(NAME debug_view_data COMMAND debug_view_tests)
endif()
