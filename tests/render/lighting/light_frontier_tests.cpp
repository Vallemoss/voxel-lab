// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/lighting/LightVolume.hpp"
#include <algorithm>
#include <cassert>
#include <deque>
#include <limits>
#include <stdexcept>
namespace {
constexpr int index(int x,int y,int z){return x+LightSide*(y+LightSide*z);}
bool in(int x,int y,int z){return x>=0&&x<LightSide&&y>=0&&y<LightSide&&z>=0&&z<LightSide;}
LightVolume referenceVolume(GridPosition minimum,const LightRead& read,const SkyRead& sky,std::optional<GridPosition> held){
 for(int c:{minimum.x,minimum.y,minimum.z})if(c>std::numeric_limits<int>::max()-LightSide)throw std::out_of_range("Light volume origin");
 LightVolume result;result.minimum=minimum;result.cells.resize(LightCellCount);
 result.blocked.resize(LightCellCount);auto& solid=result.blocked;std::deque<int> queue;
 for(int z=0;z<LightSide;++z)for(int x=0;x<LightSide;++x){
  const int roof=sky(minimum.x+x,minimum.z+z);
  bool visible=static_cast<long long>(minimum.y)+LightSide-1>roof;
  for(int y=LightSide-1;y>=0;--y){
   GridPosition p{minimum.x+x,minimum.y+y,minimum.z+z};const int i=index(x,y,z);const auto cell=read(p);
   solid[i]=cell.status!=BlockQueryStatus::Available||isOpaqueFullCube(cell.type)||!isKnownBlock(cell.type);
   if(solid[i])visible=false;
   auto& v=result.cells[i];if(visible)v[0]=15;
   if(isTorch(cell.type))v={v[0],TorchEmission[0],TorchEmission[1],TorchEmission[2]};
   if(cell.type==BlockType::Lava)v={v[0],15,7,1};
   if(held&&samePosition(p,*held)&&!solid[i]){v[1]=TorchEmission[0];v[2]=TorchEmission[1];v[3]=TorchEmission[2];}
   if(v[0]||v[1])queue.push_back(i);
  }
 }
 constexpr int d[6][3]{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
 while(!queue.empty()){
  const int i=queue.front();queue.pop_front();++result.propagationSteps;
  const int x=i%LightSide,y=(i/LightSide)%LightSide,z=i/(LightSide*LightSide);
  for(const auto& s:d){const int xx=x+s[0],yy=y+s[1],zz=z+s[2];if(!in(xx,yy,zz))continue;
   const int j=index(xx,yy,zz);if(solid[j])continue;bool changed=false;
   for(int c=0;c<4;++c){const int value=result.cells[i][c]-1;if(value>result.cells[j][c]){result.cells[j][c]=std::uint8_t(value);changed=true;}}
   if(changed)queue.push_back(j);
  }
 }
 return result;
}

int testFrontier(){
 const auto air=[](GridPosition){return BlockQuery{BlockQueryStatus::Available,BlockType::Air};};
 const auto sky=[](int,int){return -100;};
 auto empty=buildLightVolume({-16,-16,-16},air,sky);
 auto old=referenceVolume({-16,-16,-16},air,sky,{});
 assert(empty.cells==old.cells&&empty.propagationSteps==0&&old.propagationSteps==LightCellCount);
 for(unsigned seed=1;seed<=12;++seed){
  const auto read=[&](GridPosition v){
   auto h=std::uint32_t(v.x)*73856093u^std::uint32_t(v.y)*19349663u^std::uint32_t(v.z)*83492791u^seed;
   if(h%47==0)return BlockQuery{};
   return BlockQuery{BlockQueryStatus::Available,h%181==0?BlockType::Lava:h%173==0?BlockType::Torch:h%7==0?BlockType::Stone:BlockType::Air};
  };
  const auto roof=[&](int x,int z){return int((std::uint32_t(x)^std::uint32_t(z)^seed)%25)-12;};
  GridPosition origin{-16-int(seed),-16,-16};auto held=std::optional<GridPosition>{{-2,0,-3}};
  auto actual=buildLightVolume(origin,read,roof,held),expected=referenceVolume(origin,read,roof,held);
  assert(actual.cells==expected.cells&&actual.blocked==expected.blocked);
 }
 return 0;
}
const bool registered=test_harness::add("light_frontier_matches_full_flood_reference",testFrontier);
}
