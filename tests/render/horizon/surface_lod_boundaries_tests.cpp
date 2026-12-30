// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include <cassert>
#include <map>
#include <algorithm>
#include <cmath>
namespace voxel_tests::surface_lod_boundaries {
int run(){
 TerrainSettings flat{1337,0,0,TerrainProfile::Classic};
 for(int step:{1,2,4}){
  auto mesh=buildHorizonMesh(flat,-1,0,step);
  assert(mesh.ready&&mesh.bounds.min[1]==.5&&mesh.bounds.max[1]==.5);
  for(auto v:mesh.vertices)assert((v.flags&7)==2);
 }
 auto settings=terrainPreset(TerrainProfile::Natural,1337);
 for(int step:{1,2,4})for(int cx:{-2,0,3}){
  auto mesh=buildHorizonMesh(settings,cx,1,step);assert(mesh.ready);
  std::map<int,float> edge;
  for(std::size_t i=0;i<mesh.vertices.size();i+=4){
   auto a=mesh.vertices[i],b=mesh.vertices[i+1],c=mesh.vertices[i+2],d=mesh.vertices[i+3];
   if((a.flags&7)!=2||std::max({a.x,b.x,c.x,d.x})!=15.5f)continue;
   float low=std::min({a.z,b.z,c.z,d.z}),high=std::max({a.z,b.z,c.z,d.z});
   for(int z=int(low+.5f);z<high+.5f;++z)edge[z]=a.y;
  }
  assert(edge.size()==16);
  for(int z=0;z<16;++z){HorizonColumn column;assert(sampleHorizonColumn(settings,cx*16+15,16+z,column));assert(edge.at(z)==column.height+.5f);}
 }
return 0;
}
const bool registered=test_harness::add("surface_lod_boundaries",run);
}
