# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

add_executable(terrain_gpu_tests EXCLUDE_FROM_ALL
    tests/gpu/terrain_gpu_tests.cpp
    src/render/hud/StatsOverlay.cpp
    src/app/TerrainLoading.cpp
    src/render/hud/HotbarOverlay.cpp
    ${VOXEL_SCENE_SOURCES}
)
target_include_directories(terrain_gpu_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_definitions(terrain_gpu_tests PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(terrain_gpu_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
target_link_libraries(terrain_gpu_tests PRIVATE
    voxel_atlas voxel_persistence voxel_terrain_stream voxel_mesh voxel_visibility voxel_diagnostics
    voxel_glad voxel_stb glfw glm::glm
)
target_link_libraries(terrain_gpu_tests PRIVATE voxel_horizon voxel_terrain_visual voxel_features)

add_executable(hud_gpu_tests EXCLUDE_FROM_ALL
    tests/gpu/hud_gpu_tests.cpp
    src/render/hud/HotbarOverlay.cpp
    src/render/hud/StatsOverlay.cpp
)
target_compile_definitions(hud_gpu_tests PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(hud_gpu_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
target_link_libraries(hud_gpu_tests PRIVATE voxel_atlas voxel_glad voxel_diagnostics glfw)

add_executable(torch_gpu_tests EXCLUDE_FROM_ALL
    tests/gpu/torch_gpu_tests.cpp
    tests/gpu/water_visibility.cpp
    tests/gpu/skylight_retention.cpp
    tests/gpu/static_lighting.cpp
    tests/gpu/edit_coverage.cpp
    tests/gpu/lighting_continuity.cpp
    tests/gpu/cave_readability.cpp
    ${VOXEL_SCENE_SOURCES}
    src/render/torch/TorchRenderer.cpp
    src/render/hud/HotbarOverlay.cpp
    src/render/lighting/LocalLighting.cpp
    src/render/lighting/StaticLighting.cpp
)
target_compile_definitions(torch_gpu_tests PRIVATE GLFW_INCLUDE_NONE)
target_compile_options(torch_gpu_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
target_link_libraries(torch_gpu_tests PRIVATE
    voxel_features voxel_terrain_visual voxel_horizon voxel_atlas voxel_terrain_stream voxel_visibility
    voxel_diagnostics voxel_glad glfw glm::glm
)
