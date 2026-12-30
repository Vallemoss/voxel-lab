// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/water/FluidSurface.hpp"
#include <cassert>
namespace voxel_tests::absent_fluid_target {
int run(){
 TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});TerrainVisualCache cache;
 auto empty=buildFluidSurface(source,{0,0,0},&cache);assert(empty.ready&&empty.indices.empty()&&cache.sourceReads==1);
 assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(source.active,1,2,1,BlockType::Water));invalidateTerrainVisualCache(cache,{1,2,1});
 auto water=buildFluidSurface(source,{0,0,0},&cache);assert(water.ready&&water.waterIndices==36&&water.lavaIndices==0);
return 0;
}
const bool registered=test_harness::add("absent_fluid_target",run);
}
