// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/vegetation/SurfaceFeatures.hpp"
#include <cassert>
namespace voxel_tests::volumetric_surface_features {
int run(){
 std::vector<unsigned char> pixels(69*16*16*4);
 for(unsigned layer:PlantLayers)for(int y=0;y<16;++y){auto i=(layer*256+y*16+8)*4;pixels[i+3]=255;}
 for(unsigned kind=0;kind<5;++kind){
  auto flat=buildPlantGeometry(pixels,kind,false),volume=buildPlantGeometry(pixels,kind,true);
  assert(flat.indices.size()==(kind==1?24:12)&&volume.indices.size()>flat.indices.size());
  for(auto index:volume.indices)assert(index<volume.vertices.size());
  float height=0;for(auto v:volume.vertices){height=std::max(height,v.y);assert(v.flags>>3>=16&&v.flags>>3<=21);assert(v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);}
  assert(height==(kind==1?2:1));
 }
 TerrainRegionSet source(terrainPreset(TerrainProfile::Plains,1337));
 for(int z=-1;z<=0;++z)for(int x=-1;x<=0;++x)for(int y=0;y<2;++y)assert(activateTerrainRegion(source,{x,y,z})==TerrainRegionStatus::Generated);
 auto plants=gatherSurfacePlants(source,{0,12,0});std::size_t count=0;
 for(auto& kind:plants)count+=kind.size();
 assert(count>0&&count<400);
 auto next=gatherSurfacePlants(source,{0,12,0});for(unsigned k=0;k<5;++k)assert(plants[k].size()==next[k].size());
 assert(buildPlantGeometry({},0,true).indices.empty());
return 0;
}
const bool registered=test_harness::add("volumetric_surface_features",run);
}
