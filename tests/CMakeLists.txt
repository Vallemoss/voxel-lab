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
 target_link_libraries(voxel_${suite}_tests PRIVATE voxel_world voxel_terrain_stream voxel_persistence voxel_horizon voxel_mesh voxel_visibility voxel_diagnostics voxel_benchmark voxel_benchmark_scene voxel_exploration)
 add_test(NAME regression.${suite} COMMAND voxel_${suite}_tests)
 set_tests_properties(regression.${suite} PROPERTIES LABELS "regression;${suite}" TIMEOUT 90)
endforeach()
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
 add_test(NAME tools.asset_exports COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/texture_asset_tests.py")
 add_test(NAME tools.capture_comparison COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/compare_exploration_tests.py")
 set_tests_properties(tools.asset_exports tools.capture_comparison PROPERTIES LABELS "tools;diagnostics")
endif()

# Fault injection replaces global allocation operators and must remain process-isolated.
add_executable(region_allocation_faults terrain/region_allocation_faults.cpp)
target_compile_options(region_allocation_faults PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
target_link_libraries(region_allocation_faults PRIVATE voxel_terrain_regions voxel_mesh)
add_test(NAME regression.allocation_failures COMMAND region_allocation_faults)
set_tests_properties(regression.allocation_failures PROPERTIES LABELS "regression;terrain;fault-injection")

if(Python3_Interpreter_FOUND)
 add_test(NAME tools.ui_assets COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/ui_asset_tests.py")
 add_test(NAME tools.runtime_capture COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/runtime_capture_tests.py")
 set_tests_properties(tools.runtime_capture PROPERTIES LABELS "tools;diagnostics")
endif()
