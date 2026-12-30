# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

add_library(studio_core STATIC ../src/terrain/recipe/Recipe.cpp)
target_link_libraries(studio_core PUBLIC voxel_terrain)
target_compile_options(studio_core PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(studio_core PUBLIC .)
if(BUILD_TESTING)
    add_executable(studio_tests tests/StudioTests.cpp)
    target_link_libraries(studio_tests PRIVATE studio_core)
    target_compile_options(studio_tests PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic)
    add_test(NAME studio_contracts COMMAND studio_tests)
endif()
target_sources(studio_core PRIVATE ../src/terrain/recipe/Sampler.cpp)
if(NOT TARGET voxel_glad)
    find_package(glfw3 3.3 CONFIG REQUIRED)
    find_package(glm CONFIG REQUIRED)
    add_library(voxel_glad STATIC ../external/glad/src/gl.c)
    target_include_directories(voxel_glad PUBLIC ../external/glad/include)
endif()
include(FetchContent)
FetchContent_Declare(imgui
    URL https://codeload.github.com/ocornut/imgui/zip/refs/tags/v1.91.9b-docking
    URL_HASH SHA256=ca3471ed0c472b210fc37242e0b6338f37574f77f8bc1303befc040f0c22f06b)
FetchContent_MakeAvailable(imgui)
configure_file("${imgui_SOURCE_DIR}/LICENSE.txt" "${PROJECT_BINARY_DIR}/licenses/ImGui.txt" COPYONLY)
add_library(studio_ui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(studio_ui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(studio_ui PUBLIC glfw)
target_compile_definitions(studio_ui PUBLIC GLFW_INCLUDE_NONE)
add_executable(world_studio Main.cpp)
set_target_properties(world_studio PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
target_link_libraries(world_studio PRIVATE studio_core studio_ui voxel_glad glm::glm)
target_compile_options(world_studio PRIVATE -Wall -Wextra -Wpedantic)
target_sources(studio_core PRIVATE Preview.cpp)
target_link_libraries(studio_core PUBLIC voxel_horizon)
target_sources(world_studio PRIVATE View.cpp)
target_link_libraries(world_studio PRIVATE voxel_atlas)
target_compile_definitions(world_studio PRIVATE STUDIO_ATLAS="${PROJECT_SOURCE_DIR}/assets/textures/low/atlas.png")
if(BUILD_TESTING)
    add_executable(studio_benchmark tests/PreviewBenchmark.cpp)
    target_link_libraries(studio_benchmark PRIVATE studio_core)
    add_test(NAME studio_opengl COMMAND world_studio --smoke)
    set_tests_properties(studio_opengl PROPERTIES TIMEOUT 60)
endif()
