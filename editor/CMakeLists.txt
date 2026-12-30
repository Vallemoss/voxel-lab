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
