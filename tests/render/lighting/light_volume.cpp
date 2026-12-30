// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/lighting/LightVolume.hpp"
#include <cassert>
#include <algorithm>
#include <limits>
namespace {int lightTest(){
 bool source=true;
 const LightRead read=[&](GridPosition p)->BlockQuery {
  if(p.x==0)return {BlockQueryStatus::Available,BlockType::Stone};
  if(source&&p.x==-2&&p.y==0&&p.z==0)return {BlockQueryStatus::Available,BlockType::Torch};
  return {BlockQueryStatus::Available,BlockType::Air};
 };
 const SkyRead sealed=[](int,int){return 200;};
 auto a=buildLightVolume({-16,-16,-16},read,sealed);
 assert(a.sample({-2,0,0})[1]==14&&a.sample({-3,0,0})[1]==13);
 assert(a.sample({1,0,0})[1]==0&&a.sample({-2,0,0})[0]==0);
 source=false;auto b=buildLightVolume({-16,-16,-16},read,sealed);assert(b.sample({-2,0,0})[1]==0);
 auto c=buildLightVolume({-16,-16,-16},read,sealed,GridPosition{-2,0,0});assert(c.sample({-3,0,0})[1]==13);
 auto d=buildLightVolume({-16,-16,-16},read,[](int,int){return -100;});assert(d.sample({-2,0,0})[0]==15);
 auto unknown=buildLightVolume({-16,-16,-16},[](GridPosition){return BlockQuery{};},sealed,GridPosition{0,0,0});
 assert(unknown.sample({0,0,0})[1]==0&&a.sample({100,0,0})==LightPixel{});
 assert(a.propagationSteps<LightCellCount*16);
 return 0;}const bool reg=test_harness::add("occluded_sky_rgb_light_and_removal",lightTest);}

namespace {int occupancyTest(){
 const auto v=buildLightVolume({-16,-16,-16},[](GridPosition p)->BlockQuery{
  return {BlockQueryStatus::Available,p.x==0?BlockType::Stone:BlockType::Air};
 },[](int,int){return -100;});
 assert(v.blocked.size()==LightCellCount);
 for(int z=0;z<LightSide;++z)for(int y=0;y<LightSide;++y){
  const auto i=16+LightSide*(y+LightSide*z);
  assert(v.blocked[i]&&v.cells[i]==LightPixel{});
  assert(!v.blocked[i+1]&&v.cells[i+1][0]==15);
 }
 return 0;}const bool occupancyReg=test_harness::add("light_occupancy_is_separate_from_radiance",occupancyTest);}

namespace {int connectedCornerProof(){
 // Independent breadth-first oracle over every nonempty subgraph of cube corners.
 // This bound justifies the four flood iterations in the terrain shader.
 for(unsigned mask=1;mask<256;++mask)for(int root=0;root<8;++root)if(mask&(1u<<root)){
  std::array<int,8> distance;distance.fill(-1);distance[root]=0;
  std::vector<int> queue{root};
  for(std::size_t i=0;i<queue.size();++i)for(int axis:{1,2,4}){
   const int next=queue[i]^axis;
   if((mask&(1u<<next))&&distance[next]<0){distance[next]=distance[queue[i]]+1;queue.push_back(next);}
  }
  for(int d:distance)assert(d<=4);
 }
 return 0;}const bool cornerProofReg=test_harness::add("connected_light_corner_graph_diameter",connectedCornerProof);}

namespace {int torchEmissionTest(){
 const auto air=[](GridPosition){return BlockQuery{BlockQueryStatus::Available,BlockType::Air};};
 const auto sky=[](int,int){return 200;};
 const auto held=buildLightVolume({-16,-16,-16},air,sky,GridPosition{0,0,0});
 const auto placed=buildLightVolume({-16,-16,-16},[](GridPosition p){return BlockQuery{BlockQueryStatus::Available,samePosition(p,{0,0,0})?BlockType::Torch:BlockType::Air};},sky);
 assert(held.cells==placed.cells);
 for(int axis=0;axis<3;++axis)for(int sign:{-1,1})for(int distance=0;distance<=15;++distance){
  GridPosition p;int* v[3]={&p.x,&p.y,&p.z};*v[axis]=distance*sign;
  assert(held.sample(p)[1]==std::max(0,14-distance));
 }
 return 0;}const bool emissionReg=test_harness::add("held_and_placed_torch_emission_identical",torchEmissionTest);}
