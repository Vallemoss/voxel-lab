// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "terrain/TerrainRegions.hpp"
#include <cassert>
#include <limits>
#include <iostream>
namespace voxel_tests::horizon_proxy_materials {
namespace {
bool identical(const HorizonMesh& a,const HorizonMesh& b){
 if(a.ready!=b.ready||a.indices!=b.indices||a.vertices.size()!=b.vertices.size())return false;
 for(std::size_t i=0;i<a.vertices.size();++i){const auto& x=a.vertices[i];const auto& y=b.vertices[i];
  if(x.x!=y.x||x.y!=y.y||x.z!=y.z||x.u!=y.u||x.v!=y.v||x.flags!=y.flags)return false;
 }
 return true;
}
}
int surface(){
 TerrainSettings settings{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet source(settings);
 assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 const auto baseline=buildHorizonMesh(settings,0,0,4,&source);assert(baseline.ready);
 // A small mounted torch must not turn a flat column into a full-height tower.
 for(auto type:{BlockType::Torch,BlockType::TorchEast,BlockType::TorchWest,BlockType::TorchSouth,BlockType::TorchNorth}){
  for(int p:{2,3,4})assert(setBlock(source.active,p,12,p,type));
  HorizonColumn column;
  bool clean=true;
  for(int step:{1,2,4}){auto mesh=buildHorizonMesh(settings,0,0,step,&source);std::cout<<"surface type="<<unsigned(type)<<" step="<<step<<" maxY="<<mesh.bounds.max[1]<<std::endl;clean&=mesh.ready&&mesh.bounds.max[1]==.5;}
  assert(clean);
  assert(sampleHorizonColumn(settings,2,2,column,&source)&&column.height==0&&column.type==BlockType::Grass);
 }
 return 0;
}
int cave(){
 TerrainSettings settings{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet source(settings);
 assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 const auto baseline=buildCaveHorizonMesh(settings,0,0,&source);assert(baseline.ready);
 assert(setBlock(source.active,2,12,2,BlockType::Torch));
 // Compare all vertices/materials, so even an isolated phantom 4x4x4 cube fails.
 auto torch=buildCaveHorizonMesh(settings,0,0,&source);
 std::cout<<"cave baselineVertices="<<baseline.vertices.size()<<" torchVertices="<<torch.vertices.size()<<std::endl;
 assert(identical(baseline,torch));
 return 0;
}
int sourceGuard(){
 TerrainSettings settings{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet source(settings);
 assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 for(int field=0;field<4;++field){auto wrong=settings;
  if(field==0)++wrong.seed;else if(field==1)wrong.profile=TerrainProfile::Crags;else if(field==2)--wrong.minimumSurfaceY;else ++wrong.maximumSurfaceY;
  assert(!buildHorizonMesh(wrong,0,0,1,&source).ready);
  assert(!buildCaveHorizonMesh(wrong,0,0,&source).ready);
 }
 return 0;
}
const bool a=test_harness::add("horizon_torch_surface_proxy",surface);
const bool b=test_harness::add("horizon_torch_cave_proxy",cave);
const bool c=test_harness::add("horizon_proxy_source_settings",sourceGuard);
}

namespace voxel_tests::horizon_proxy_edges {
int run(){
 TerrainSettings settings{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet source(settings);
 for(GridPosition region: {GridPosition{-1,0,-1},GridPosition{0,0,-1},GridPosition{-1,0,0},GridPosition{0,0,0}})
  assert(activateTerrainRegion(source,region)==TerrainRegionStatus::Generated);
 // Boundary edit/material reads must agree with the actual stored cell at every LOD.
 for(auto type:{BlockType::Grass,BlockType::Dirt,BlockType::Stone,BlockType::Cobblestone,BlockType::OakPlanks,BlockType::OakLog,BlockType::Sand,BlockType::Gravel,BlockType::Water,BlockType::Lava}){
  assert(setBlock(source.active,-1,5,-1,type));assert(setBlock(source.active,0,5,-1,type));
  HorizonColumn c;assert(sampleHorizonColumn(settings,-1,-1,c,&source)&&c.height==5&&c.type==type);
  assert(sampleHorizonColumn(settings,0,-1,c,&source)&&c.height==5&&c.type==type);
  for(int step:{1,2,4})for(int cx:{-1,0}){
   auto m=buildHorizonMesh(settings,cx,-1,step,&source);assert(m.ready&&m.vertices.size()<65536);
   const float edgeX=cx==-1?15.5f:-.5f;bool top=false;
   for(const auto& v:m.vertices){if(v.x==edgeX&&v.z==15.5f&&(v.flags&7)==2&&v.y==5.5f){top=true;assert((v.flags>>3)==blockFaceLayer(type,2));}}
   assert(top);for(auto i:m.indices)assert(i<m.vertices.size());
  }
 }
 // Moving active data to the inactive cache must preserve the exact mesh and materials.
 auto active=buildHorizonMesh(settings,-1,-1,2,&source);
 source.active.changes.chunks.clear();
 assert(deactivateTerrainRegion(source,{-1,0,-1})==TerrainRegionStatus::Deactivated);
 auto inactive=buildHorizonMesh(settings,-1,-1,2,&source);
 assert(active.indices==inactive.indices&&active.vertices.size()==inactive.vertices.size());
 for(std::size_t i=0;i<active.vertices.size();++i){const auto& a=active.vertices[i];const auto& b=inactive.vertices[i];assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.flags==b.flags);}
 constexpr int safe=std::numeric_limits<int>::max()/16-4;
 for(int cx:{-safe,-1,0,safe})for(int step:{1,2,4}){
  auto m=buildHorizonMesh(settings,cx,-1,step);assert(m.ready&&validBounds(m.bounds));
  for(auto i:m.indices)assert(i<m.vertices.size());
 }
 assert(!buildCaveHorizonMesh(settings,std::numeric_limits<int>::min(),0).ready);
 assert(!buildCaveHorizonMesh(settings,std::numeric_limits<int>::max(),0).ready);
 return 0;
}
const bool registered=test_harness::add("horizon_proxy_material_edges",run);
}
