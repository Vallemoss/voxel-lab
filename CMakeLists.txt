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

# Shared world data: no graphics dependency
add_library(voxel_world STATIC
    src/World.cpp
    src/BlockEditing.cpp
    src/Collision.cpp
    src/PlayerBody.cpp
    src/PlayerMovement.cpp
    src/PlayerPhysics.cpp
    src/PlayerView.cpp
    src/PlayerTestScene.cpp
    src/Raycast.cpp
    src/SceneSpace.cpp
    src/WorldChanges.cpp
    src/Coordinates.cpp
    src/Chunk.cpp
    src/Region.cpp
)
target_include_directories(voxel_world PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_world PRIVATE -Wall -Wextra -Wpedantic)

# CPU surface extraction consumes world data, with no graphics dependency
add_library(voxel_surface STATIC src/Surface.cpp)
target_include_directories(voxel_surface PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_surface PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_surface PUBLIC voxel_world)

# CPU textured geometry consumes surface descriptors
add_library(voxel_mesh STATIC src/Mesh.cpp)
target_include_directories(voxel_mesh PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_mesh PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(voxel_mesh PUBLIC voxel_surface)

# Diagnostics data and formatting: independent of graphics
add_library(voxel_diagnostics STATIC src/Performance.cpp)
target_include_directories(voxel_diagnostics PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(voxel_diagnostics PRIVATE -Wall -Wextra -Wpedantic)

if(VOXEL_BUILD_GAME)
    # Installed dependencies: use the UCRT64 packages
    find_package(glfw3 3.3 CONFIG REQUIRED)
    find_package(glm CONFIG REQUIRED)

    # Vendored GLAD, compiled as C
    add_library(voxel_glad STATIC external/glad/src/gl.c)
    target_include_directories(voxel_glad PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include")

    # Vendored PNG decoder, implemented in one translation unit
    add_library(voxel_stb STATIC external/stb/stb_image.cpp)
    target_include_directories(voxel_stb PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external/stb")

    # Game executable
    add_executable(voxel
        main.cpp
        src/Camera.cpp
        src/Input.cpp
        src/Renderer.cpp
    )
    if(VOXEL_ENABLE_MESH_EDIT_DEMO)
        target_sources(voxel PRIVATE src/MeshEditDemo.cpp)
        target_compile_definitions(voxel PRIVATE VOXEL_ENABLE_MESH_EDIT_DEMO)
    endif()
    target_compile_definitions(voxel PRIVATE GLFW_INCLUDE_NONE)
    target_compile_options(voxel PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(voxel PRIVATE voxel_world voxel_mesh voxel_diagnostics voxel_glad voxel_stb glfw glm::glm)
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
endif()