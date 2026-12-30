// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/water/FluidSurface.hpp"
#include <cassert>
namespace voxel_tests::fluid_surface_seams {
int run(){
 auto settings=terrainPreset(TerrainProfile::Reaches,1337);settings.minimumSurfaceY=settings.maximumSurfaceY=-100;
 TerrainRegionSet source(settings);assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(source.active,15,5,8,BlockType::Water)&&setBlock(source.active,16,5,8,BlockType::Water));
 auto first=buildFluidSurface(source,{0,0,0}),next=buildFluidSurface(source,{1,0,0});
 assert(first.ready&&next.ready&&first.waterIndices==30&&next.waterIndices==30);
 assert(setBlock(source.active,14,5,8,BlockType::Stone));first=buildFluidSurface(source,{0,0,0});assert(first.waterIndices==24);
 assert(setBlock(source.active,15,6,8,BlockType::Lava));first=buildFluidSurface(source,{0,0,0});assert(first.waterIndices==24&&first.lavaIndices==36);
 for(auto index:first.indices)assert(index<first.vertices.size());
return 0;
}
const bool registered=test_harness::add("fluid_surface_seams",run);
}
