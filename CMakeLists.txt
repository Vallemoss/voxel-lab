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
add_library(voxel_atlas STATIC src/render/materials/Atlas.cpp)
target_include_directories(voxel_atlas PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(voxel_atlas PUBLIC voxel_stb)
target_compile_options(voxel_atlas PRIVATE -Wall -Wextra -Wpedantic)

# Shared world data: no graphics dependency
add_library(voxel_world STATIC
    src/world/TorchSupport.cpp
    src/render/torch/TorchGeometry.cpp
    src/render/torch/TorchSmoke.cpp
    src/render/lighting/LightVolume.cpp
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
add_library(voxel_terrain STATIC
    src/terrain/Terrain.cpp
    src/terrain/TerrainChunk.cpp
    src/terrain/Climate.cpp
    src/terrain/BiomeFields.cpp
    src/terrain/SurfaceSurvey.cpp
    src/terrain/NoiseFields.cpp
    src/terrain/LandscapeFields.cpp
    src/terrain/LandformSurvey.cpp
    src/terrain/GeologyFields.cpp
    src/terrain/GeologySoil.cpp
    src/terrain/GeologyHabitat.cpp
)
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
add_library(voxel_bounds STATIC src/render/geometry/Bounds.cpp)
target_include_directories(voxel_bounds PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_bounds PRIVATE -Wall -Wextra -Wpedantic)

# Conservative visibility data; no OpenGL or GLM dependency
add_library(voxel_visibility STATIC src/render/geometry/Frustum.cpp)
target_include_directories(voxel_visibility PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_visibility PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_visibility PUBLIC voxel_bounds)

# CPU surface extraction consumes world data, with no graphics dependency
add_library(voxel_surface STATIC src/render/geometry/Surface.cpp)
target_include_directories(voxel_surface PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_surface PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_surface PUBLIC voxel_world)

# CPU textured geometry consumes surface descriptors
add_library(voxel_mesh STATIC src/render/geometry/Mesh.cpp)
target_include_directories(voxel_mesh PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_mesh PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_mesh PUBLIC voxel_surface voxel_bounds)

# Deterministic benchmark-only World fixtures; independent of graphics
add_library(voxel_benchmark_scene STATIC src/diagnostics/BenchmarkScene.cpp)
target_include_directories(voxel_benchmark_scene PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_benchmark_scene PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_benchmark_scene PUBLIC voxel_world)

# Diagnostics data and formatting: independent of graphics
add_library(voxel_diagnostics STATIC
    src/diagnostics/SessionLog.cpp
    src/diagnostics/Performance.cpp
    src/diagnostics/StatsPanel.cpp
    src/diagnostics/DebugView.cpp
)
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

add_library(voxel_persistence STATIC
    src/persistence/Save.cpp
    src/persistence/SaveFile.cpp
    src/persistence/SaveCapture.cpp
    src/persistence/SaveRestore.cpp
)
target_link_libraries(voxel_persistence PUBLIC voxel_terrain_stream)
target_compile_options(voxel_persistence PRIVATE -Wall -Wextra -Wpedantic)

add_library(voxel_horizon STATIC
    src/render/horizon/HorizonMesh.cpp
    src/render/horizon/HorizonCache.cpp
    src/render/horizon/CaveHorizon.cpp
    src/render/horizon/ExactColumnMesh.cpp
)
target_include_directories(voxel_horizon PUBLIC src)
target_link_libraries(voxel_horizon PUBLIC voxel_terrain voxel_bounds voxel_world voxel_terrain_regions)
target_compile_options(voxel_horizon PRIVATE -Wall -Wextra -Wpedantic)

find_package(Threads REQUIRED)
target_sources(voxel_horizon PRIVATE src/render/horizon/HorizonWorker.cpp)
target_link_libraries(voxel_horizon PUBLIC Threads::Threads)

# Exact visual columns keep underground geometry independent of the physical Y window.
add_library(voxel_terrain_visual STATIC
    src/render/streaming/TerrainVisual.cpp
    src/render/streaming/NativeWorker.cpp
    src/render/water/FluidSurface.cpp
)
target_include_directories(voxel_terrain_visual PUBLIC src)
target_link_libraries(voxel_terrain_visual PUBLIC voxel_terrain_regions voxel_mesh)
target_compile_options(voxel_terrain_visual PRIVATE -Wall -Wextra -Wpedantic)

# CPU model construction remains testable without an OpenGL context.
add_library(voxel_features STATIC
    src/render/vegetation/SurfaceFeatures.cpp
    src/render/lighting/SkylightCache.cpp
    src/render/water/WaterEffects.cpp
    src/render/streaming/RoofWorker.cpp
)
target_link_libraries(voxel_features PUBLIC voxel_horizon voxel_world voxel_terrain_visual)
target_compile_options(voxel_features PRIVATE -Wall -Wextra -Wpedantic)

if(VOXEL_BUILD_GAME)
    # Installed dependencies: use the UCRT64 packages
    find_package(glfw3 3.3 CONFIG REQUIRED)
    find_package(glm CONFIG REQUIRED)

    # Vendored GLAD, compiled as C
    add_library(voxel_glad STATIC external/glad/src/gl.c)
    target_include_directories(voxel_glad PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include")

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

    # Shared scene passes for the game, integration tests and graphics probes.
    set(VOXEL_SCENE_SOURCES
        src/app/Camera.cpp
        src/render/Renderer.cpp
        src/render/horizon/HorizonRenderer.cpp
        src/render/streaming/VolumeRenderer.cpp
        src/render/vegetation/FeatureRenderer.cpp
        src/render/water/FluidRenderer.cpp
        src/render/water/WaterEffectRenderer.cpp
    )

    # Game executable
    add_executable(voxel
        main.cpp
        ${VOXEL_SCENE_SOURCES}
        src/app/Input.cpp
        src/app/TerrainLoading.cpp
        src/render/hud/StatsOverlay.cpp
        src/render/hud/HotbarOverlay.cpp
        src/render/torch/TorchRenderer.cpp
        src/render/lighting/LocalLighting.cpp
        src/render/lighting/StaticLighting.cpp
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
    target_link_libraries(voxel PRIVATE
        voxel_atlas voxel_persistence voxel_terrain_stream voxel_world voxel_mesh voxel_visibility
        voxel_diagnostics voxel_benchmark voxel_benchmark_scene voxel_glad voxel_stb glfw glm::glm
    )
    target_link_libraries(voxel PRIVATE voxel_horizon voxel_terrain_visual voxel_features)
endif()

# Keep tool and GPU executables in the original build directory.
include(tools/Targets.cmake)
if(BUILD_TESTING)
    add_subdirectory(tests)
    if(VOXEL_BUILD_GAME)
        include(tests/gpu/Targets.cmake)
    endif()
endif()

option(VOXEL_BUILD_EDITOR "Build the developer-only Voxel Lab World Studio" OFF)
if(VOXEL_BUILD_EDITOR)
    add_subdirectory(editor)
endif()
