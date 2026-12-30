# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

# Semantic CPU suites. OpenGL integration remains an explicit opt-in target.
foreach(suite world player terrain render persistence diagnostics)
    file(GLOB_RECURSE suite_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${suite}/*.cpp")
    list(FILTER suite_sources EXCLUDE REGEX "(atlas_decode_tests|region_allocation_faults)[.]cpp$")
    add_executable(voxel_${suite}_tests SuiteMain.cpp ${suite_sources})
    target_include_directories(voxel_${suite}_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(voxel_${suite}_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_libraries(voxel_${suite}_tests PRIVATE
        voxel_world voxel_terrain_stream voxel_persistence voxel_horizon voxel_mesh voxel_visibility
        voxel_diagnostics voxel_benchmark voxel_benchmark_scene voxel_exploration
    )
    add_test(NAME regression.${suite} COMMAND voxel_${suite}_tests)
    set_tests_properties(regression.${suite} PROPERTIES LABELS "regression;${suite}" TIMEOUT 90)
endforeach()
target_link_libraries(voxel_render_tests PRIVATE voxel_terrain_visual voxel_features)

add_executable(atlas_tests render/materials/atlas_decode_tests.cpp)
set_target_properties(atlas_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
target_link_libraries(atlas_tests PRIVATE voxel_atlas voxel_mesh)
target_compile_options(atlas_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
add_test(NAME atlas_data COMMAND atlas_tests "${PROJECT_SOURCE_DIR}")
set_tests_properties(atlas_data PROPERTIES LABELS "render;assets")

# Fault injection replaces global allocation operators and must remain process-isolated.
add_executable(region_allocation_faults terrain/region_allocation_faults.cpp)
target_compile_options(region_allocation_faults PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
target_link_libraries(region_allocation_faults PRIVATE voxel_terrain_regions voxel_mesh)
add_test(NAME regression.allocation_failures COMMAND region_allocation_faults)
set_tests_properties(regression.allocation_failures PROPERTIES LABELS "regression;terrain;fault-injection")

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    function(add_python_check name script)
        add_test(NAME tools.${name} COMMAND "${Python3_EXECUTABLE}" -B
                 "${CMAKE_CURRENT_SOURCE_DIR}/python/${script}_tests.py")
        set_tests_properties(tools.${name} PROPERTIES LABELS "tools;diagnostics")
    endfunction()

    add_python_check(asset_exports texture_asset)
    add_python_check(capture_comparison compare_exploration)
    add_python_check(ui_assets ui_asset)
    add_python_check(runtime_capture runtime_capture)
endif()
