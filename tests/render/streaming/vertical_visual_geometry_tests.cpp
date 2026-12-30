// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include <cassert>
namespace voxel_tests::vertical_visual_geometry {
int run(){
 TerrainRegionSet source({1337,0,0,TerrainProfile::Reaches});
 for(int cy:{-16,-9,-3,-2,-1,0,1,16}){
  auto mesh=buildTerrainVisualMesh(source,{0,cy,0});assert(mesh.status==SurfaceStatus::Ready&&mesh.missingNeighborFaces==0);

 }
 assert(activateTerrainRegion(source,{0,-1,0})==TerrainRegionStatus::Generated);
 for(int y=-32;y<-16;++y)assert(setBlock(source.active,1,y,0,BlockType::Air));
 assert(deactivateTerrainRegion(source,{0,-1,0})==TerrainRegionStatus::Deactivated);
 auto mesh=buildTerrainVisualMesh(source,{0,-2,0});assert(mesh.status==SurfaceStatus::Ready&&mesh.missingNeighborFaces==0&&!mesh.indices.empty());
 bool stone=false;for(auto v:mesh.vertices){assert(v.material==3);stone=true;}assert(stone);
return 0;
}
const bool registered=test_harness::add("vertical_visual_geometry",run);
}
