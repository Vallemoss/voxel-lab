// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include "terrain/TerrainRegions.hpp"
#include <cassert>
namespace voxel_tests::cave_lod_density {
int run(){
 TerrainSettings settings{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet source(settings);
 assert(activateTerrainRegion(source,{0,-2,0})==TerrainRegionStatus::Generated);
 for(int y=-63;y<=-33;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x)assert(setBlock(source.active,x,y,z,BlockType::Air));
 auto mesh=buildCaveHorizonMesh(settings,0,0,&source);assert(mesh.ready&&mesh.volumetric&&mesh.vertices.size()<65536);
 bool ceiling=false;
 for(auto v:mesh.vertices)if((v.flags&7)==3&&(v.flags>>3)==3&&v.y==-32.5f&&v.x<=3.5f&&v.z<=3.5f)ceiling=true;
 assert(ceiling);for(auto i:mesh.indices)assert(i<mesh.vertices.size());
return 0;
}
const bool registered=test_harness::add("cave_lod_density",run);
}
