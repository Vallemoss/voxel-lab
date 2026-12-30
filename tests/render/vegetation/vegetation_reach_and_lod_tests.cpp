// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/vegetation/FeatureLod.hpp"
#include "render/vegetation/SurfaceFeatures.hpp"
#include "render/SceneSpace.hpp"
#include <cassert>
#include <cmath>
namespace voxel_tests::vegetation_reach_and_lod {
int run(){
 assert(featureViewWeight(79)==1&&featureViewWeight(96)==0);
 assert(featureModelWeight(24)==1&&featureModelWeight(32)==0);
 for(int distance=0;distance<=104;++distance){
  assert(featureModelWeight(float(distance))>=0&&featureModelWeight(float(distance))<=1);
  if(distance)assert(featureViewWeight(float(distance))<=featureViewWeight(float(distance-1)));
 }
 TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});
 auto plants=gatherSurfacePlants(source,{2,2,2},FeaturePreloadRadius);
 std::size_t distant=0,count=0;
 for(auto& kind:plants)for(auto instance:kind){auto p=renderToWorldPoint({instance.x,instance.y,instance.z});++count;distant+=std::hypot(p[0]-2,p[2]-2)>64;}
 assert(count<1500&&distant>100);
return 0;
}
const bool registered=test_harness::add("vegetation_reach_and_lod",run);
}
