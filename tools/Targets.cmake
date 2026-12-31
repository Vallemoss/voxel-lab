# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

# A controlled, closed-channel experiment. Never linked into the game.
add_executable(water_comparison EXCLUDE_FROM_ALL tools/probes/water_comparison.cpp)
target_link_libraries(water_comparison PRIVATE voxel_world)
target_compile_options(water_comparison PRIVATE -Wall -Wextra -Wpedantic)

add_executable(water_lab EXCLUDE_FROM_ALL tools/probes/water_lab.cpp)
target_link_libraries(water_lab PRIVATE voxel_world)
if(BUILD_TESTING)
    set_target_properties(water_lab PROPERTIES EXCLUDE_FROM_ALL FALSE)
    add_test(NAME regression.water_trace COMMAND water_lab)
    set_tests_properties(regression.water_trace PROPERTIES LABELS "regression;world")
endif()

add_executable(spring_audit EXCLUDE_FROM_ALL tools/probes/spring_audit.cpp)
target_link_libraries(spring_audit PRIVATE voxel_terrain)

# CPU benchmarks
add_executable(column_stages EXCLUDE_FROM_ALL tools/benchmarks/column_stages.cpp)
target_link_libraries(column_stages PRIVATE voxel_horizon)

# Headless meshing benchmark. Wall time is observational, never a test threshold.
add_executable(mesh_benchmark EXCLUDE_FROM_ALL tools/benchmarks/mesh_benchmark.cpp)
target_link_libraries(mesh_benchmark PRIVATE voxel_mesh voxel_terrain_regions)
target_compile_options(mesh_benchmark PRIVATE -Wall -Wextra -Wpedantic)

# Compare serial and parallel meshing without a graphics context.
if(BUILD_TESTING)
    add_executable(mesh_worker_benchmark tools/benchmarks/mesh_worker_benchmark.cpp)
    target_compile_options(mesh_worker_benchmark PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(mesh_worker_benchmark PRIVATE voxel_mesh voxel_terrain_regions Threads::Threads)
    add_test(NAME mesh_worker_equivalence COMMAND mesh_worker_benchmark --check)
    set_tests_properties(mesh_worker_equivalence PROPERTIES LABELS "render;tools" TIMEOUT 30)
endif()

add_executable(terrain_benchmark EXCLUDE_FROM_ALL tools/benchmarks/terrain_benchmark.cpp)
target_link_libraries(terrain_benchmark PRIVATE voxel_mesh voxel_terrain_regions)
target_compile_options(terrain_benchmark PRIVATE -Wall -Wextra -Wpedantic)

add_executable(save_benchmark EXCLUDE_FROM_ALL tools/benchmarks/save_benchmark.cpp)
target_link_libraries(save_benchmark PRIVATE voxel_persistence)
target_compile_options(save_benchmark PRIVATE -Wall -Wextra -Wpedantic)

add_executable(signed_generation_benchmark tools/benchmarks/signed_generation_benchmark.cpp)
target_link_libraries(signed_generation_benchmark PRIVATE voxel_terrain)

add_executable(terrain_range_benchmark tools/benchmarks/terrain_range_benchmark.cpp)
target_link_libraries(terrain_range_benchmark PRIVATE voxel_terrain)
target_compile_options(terrain_range_benchmark PRIVATE -UNDEBUG)

# Explicit reproducible CPU throughput probe; excluded from ordinary builds.
add_executable(exact_columns_benchmark EXCLUDE_FROM_ALL tools/benchmarks/exact_columns_benchmark.cpp)
target_link_libraries(exact_columns_benchmark PRIVATE voxel_horizon)
target_compile_options(exact_columns_benchmark PRIVATE -Wall -Wextra -Wpedantic)

# Terrain surveys and probes

add_executable(terrain_probe tools/probes/terrain_probe.cpp)
target_link_libraries(terrain_probe PRIVATE voxel_terrain)
target_compile_options(terrain_probe PRIVATE -Wall -Wextra -Wpedantic)

add_executable(surface_survey tools/surveys/surface_survey.cpp)
target_link_libraries(surface_survey PRIVATE voxel_terrain)

add_executable(landform_survey tools/surveys/landform_survey.cpp)
target_link_libraries(landform_survey PRIVATE voxel_terrain)

add_executable(geology_survey tools/surveys/geology_survey.cpp)
target_link_libraries(geology_survey PRIVATE voxel_terrain)

# Desktop OpenGL tools
if(NOT VOXEL_BUILD_GAME)
    return()
endif()

add_executable(exploration_benchmark
    tools/benchmarks/exploration_benchmark.cpp
    src/app/TerrainLoading.cpp
    ${VOXEL_SCENE_SOURCES}
)
target_include_directories(exploration_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_definitions(exploration_benchmark PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(exploration_benchmark PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(exploration_benchmark PRIVATE
    voxel_atlas voxel_exploration voxel_terrain_stream voxel_mesh voxel_visibility voxel_diagnostics
    voxel_glad voxel_stb glfw glm::glm
)
if(WIN32)
    target_link_libraries(exploration_benchmark PRIVATE psapi)
endif()
target_link_libraries(exploration_benchmark PRIVATE voxel_horizon voxel_terrain_visual voxel_features)

add_executable(wide_world_benchmark tools/benchmarks/wide_world_benchmark.cpp ${VOXEL_SCENE_SOURCES})
target_include_directories(wide_world_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_definitions(wide_world_benchmark PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(wide_world_benchmark PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
target_link_libraries(wide_world_benchmark PRIVATE
    voxel_horizon voxel_atlas voxel_terrain_stream voxel_mesh voxel_visibility voxel_diagnostics
    voxel_glad glfw glm::glm
)
if(WIN32)
    target_link_libraries(wide_world_benchmark PRIVATE psapi)
endif()
target_link_libraries(wide_world_benchmark PRIVATE voxel_terrain_visual voxel_features)

add_executable(underground_benchmark tools/benchmarks/underground_benchmark.cpp ${VOXEL_SCENE_SOURCES})
target_include_directories(underground_benchmark PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_definitions(underground_benchmark PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(underground_benchmark PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
target_link_libraries(underground_benchmark PRIVATE
    voxel_terrain_visual voxel_horizon voxel_atlas voxel_terrain_stream voxel_mesh voxel_visibility
    voxel_diagnostics voxel_glad glfw glm::glm
)
target_link_libraries(underground_benchmark PRIVATE voxel_features)

# Scene tools use the same renderer and compiler settings. Keep optional
# probes out of the default build by passing EXCLUDE_FROM_ALL at the call site.
function(add_scene_tool target)
    add_executable(${target} ${ARGN} ${VOXEL_SCENE_SOURCES})
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_compile_definitions(${target} PRIVATE GLFW_INCLUDE_NONE)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(${target} PRIVATE
        voxel_features voxel_terrain_visual voxel_horizon voxel_atlas voxel_terrain_stream
        voxel_visibility voxel_diagnostics voxel_glad glfw glm::glm
    )
endfunction()

add_scene_tool(surface_features_benchmark tools/benchmarks/surface_features_benchmark.cpp)
add_scene_tool(streaming_probe tools/probes/streaming_probe.cpp)
add_scene_tool(geology_scene_probe EXCLUDE_FROM_ALL
    tools/probes/geology_scene_probe.cpp
    src/render/lighting/LocalLighting.cpp
)
add_scene_tool(runtime_benchmark
    tools/benchmarks/runtime_benchmark.cpp
    src/app/TerrainLoading.cpp
    src/render/lighting/LocalLighting.cpp
    src/render/lighting/StaticLighting.cpp
    src/render/torch/TorchRenderer.cpp
)

add_executable(lighting_benchmark EXCLUDE_FROM_ALL
    tools/benchmarks/lighting_benchmark.cpp
    src/render/lighting/LocalLighting.cpp
)
target_compile_definitions(lighting_benchmark PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(lighting_benchmark PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(lighting_benchmark PRIVATE
    voxel_features voxel_terrain_visual voxel_horizon voxel_atlas voxel_terrain_stream voxel_visibility
    voxel_diagnostics voxel_glad glfw glm::glm
)

if(VOXEL_BUILD_EDITOR)
    add_scene_tool(flight_probe EXCLUDE_FROM_ALL tools/probes/flight_probe.cpp src/render/lighting/LocalLighting.cpp)
endif()
