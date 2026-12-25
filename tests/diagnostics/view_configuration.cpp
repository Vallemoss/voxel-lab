// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/ViewDistance.hpp"
#include <cassert>
namespace voxel_tests::world_view_bounds {
int run(){assert(parseViewDistance("12")==12);assert(parseViewDistance("32")==32);for(auto s:{"11","33","-12","12x","","999999999999"})assert(!parseViewDistance(s));assert(viewRadiusBlocks(12)==192 && viewRadiusBlocks(32)==512);assert(insideVerticalDomain(-256)&&insideVerticalDomain(256)&&!insideVerticalDomain(-257)&&!insideVerticalDomain(257));return 0;
}
const bool registered=test_harness::add("world_view_bounds",run);
}

#include "diagnostics/Benchmark.hpp"
#include <cassert>
namespace voxel_tests::view_arguments {
int run(){const char* a[]={"voxel","--view-distance","32"};auto c=parseBenchmarkArguments(3,a);assert(c.valid&&c.viewDistance==32);
 const char* b[]={"voxel","--view-distance","33"};assert(!parseBenchmarkArguments(3,b).valid);
 const char* d[]={"voxel","--benchmark","overview","--view-distance","12"};assert(!parseBenchmarkArguments(5,d).valid);
 const char* e[]={"voxel","--view-distance","12","--view-distance","16"};assert(!parseBenchmarkArguments(5,e).valid);
return 0;
}
const bool registered=test_harness::add("view_arguments",run);
}
