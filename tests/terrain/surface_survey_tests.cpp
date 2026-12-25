// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/SurfaceSurvey.hpp"
#include <cassert>
#include <array>
#include <limits>
namespace voxel_tests::surface_survey {
int run(){
 std::array<bool,6> seen{};
 for(auto profile:{TerrainProfile::Plains,TerrainProfile::Highlands,TerrainProfile::Wilds}){
  auto settings=terrainPreset(profile,1337);
  for(int z=-512;z<=512;z+=2)for(int x=-512;x<=512;x+=2){
   const auto result=inspectSurface(settings,x,z);assert(result.supported);
   seen[static_cast<int>(result.feature)]=true;
   BlockType actual;assert(sampleTerrainBlock(settings,{x,result.height,z},actual)&&actual==result.surface);
   if(result.feature==SurfaceFeature::RockOutcrop)assert(result.fields.outcropHeight>0&&actual==BlockType::Stone);
   if(result.feature==SurfaceFeature::CaveEntrance)assert(actual==BlockType::Air);
  }
  for(int x:{-65,-64,-33,-32,-17,-16,-1,0,15,16,31,32,std::numeric_limits<int>::max()})
    assert(inspectSurface(settings,x,x).supported);
 }
 assert(seen[0]&&seen[1]&&seen[2]&&seen[3]&&seen[4]&&seen[5]);
 assert(!inspectSurface(terrainPreset(TerrainProfile::Reaches,1337),0,0).supported);
return 0;
}
const bool registered=test_harness::add("surface_survey",run);
}
