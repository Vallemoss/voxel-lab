// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "PlayerBody.hpp"
#include "world/World.hpp"
#include "world/Fluid.hpp"
#include "world/Current.hpp"
#include <cmath>
#include <algorithm>
struct WaterContact {double fraction=0;bool eyes=false;CollisionVector current{};};
inline CollisionVector waterCurrent(const World& world,int x,int y,int z){
 const auto read=[&](int i,int j,int k){return getBlock(world,i,j,k);};
 CollisionVector drift{};
 if(read(x,y,z)==BlockType::WaterFalling)drift[1]=-1.;
 // A wet impact pushes swimmers away from the curtain. Level pools stay still.
 for(auto d:std::array<std::array<int,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
  int u=x+d[0],v=z+d[1];
  if(read(u,y+1,v)!=BlockType::WaterFalling || !isWater(read(u,y,v)))continue;
  double force=fallEnergy(read,u,y,v).force();
  drift[0]-=force*d[0];
  drift[2]-=force*d[1];
 }
 return drift;
}
inline bool waterAtPoint(const World& world,CollisionVector point){
 for(double v:point)if(!std::isfinite(v)||v<INT32_MIN+2.||v>INT32_MAX-2.)return false;
 const GridPosition p{int(std::floor(point[0]+.5)),int(std::floor(point[1]+.5)),int(std::floor(point[2]+.5))};
 const auto cell=queryBlock(world,p.x,p.y,p.z);if(cell.status!=BlockQueryStatus::Available||!isWater(cell.type))return false;
 const auto above=queryBlock(world,p.x,p.y+1,p.z);
 return point[1]<p.y-.5+fluidHeight(cell.type,above.status==BlockQueryStatus::Available?above.type:BlockType::Air);
}
inline WaterContact waterContact(const World& world,const PlayerBody& body){
 WaterContact result;Aabb bounds;CollisionVector eye;
 if(!playerBounds(body,bounds)||!playerEyePosition(body,eye)||body.width>4||body.height>8)return result;
 for(int axis=0;axis<3;++axis)if(bounds.min[axis]<INT32_MIN+2.||bounds.max[axis]>INT32_MAX-2.)return result;
 result.eyes=waterAtPoint(world,eye);
 // Integrate the actual body/water intersection, including a partially submerged head.
 double volume=0;
 for(int y=int(std::floor(bounds.min[1]+.5));y<=int(std::floor(bounds.max[1]+.5));++y)
 for(int z=int(std::floor(bounds.min[2]+.5));z<=int(std::floor(bounds.max[2]+.5));++z)
 for(int x=int(std::floor(bounds.min[0]+.5));x<=int(std::floor(bounds.max[0]+.5));++x){
  const auto cell=queryBlock(world,x,y,z);if(cell.status!=BlockQueryStatus::Available||!isWater(cell.type))continue;
  const auto above=queryBlock(world,x,y+1,z);double overlap=1;
  const CollisionVector low{x-.5,y-.5,z-.5},high{x+.5,y-.5+fluidHeight(cell.type,above.type),z+.5};
  for(int a=0;a<3;++a)overlap*=std::max(0.,std::min(bounds.max[a],high[a])-std::max(bounds.min[a],low[a]));
  volume+=overlap;
 }
 if(volume>0){
  auto center=[](double a){return int(std::floor(a+.5));};
  const int x=center(body.feet[0]),z=center(body.feet[2]),y=center(body.feet[1]);
  if(x>INT32_MIN+8&&x<INT32_MAX-8&&z>INT32_MIN+8&&z<INT32_MAX-8&&y>INT32_MIN+12&&y<INT32_MAX-40){
   for(int dy=0;dy<=int(std::ceil(body.height));++dy){
    if(!isWater(getBlock(world,x,y+dy,z)))continue;
    result.current=waterCurrent(world,x,y+dy,z);
    if(result.current!=CollisionVector{})break;
   }
  }
 }
 result.fraction=std::clamp(volume/(body.width*body.width*body.height),0.,1.);return result;
}
