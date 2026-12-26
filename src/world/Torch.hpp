// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Block.hpp"
#include "Coordinates.hpp"
#include <array>
#include <algorithm>
struct TorchBox {std::array<double,3> min,max;};
inline GridPosition torchSupport(BlockType type) {
 switch(type){
 case BlockType::TorchEast:return {-1,0,0};case BlockType::TorchWest:return {1,0,0};
 case BlockType::TorchSouth:return {0,0,-1};case BlockType::TorchNorth:return {0,0,1};
 default:return {0,-1,0};
 }
}
inline BlockType mountedTorch(GridPosition face) {
 if(face.y==1)return BlockType::Torch;
 if(face.x==1)return BlockType::TorchEast;
 if(face.x==-1)return BlockType::TorchWest;
 if(face.z==1)return BlockType::TorchSouth;
 if(face.z==-1)return BlockType::TorchNorth;
 return BlockType::Air; // No ceiling fixture.
}
inline TorchBox torchBox(BlockType type) {
 TorchBox b{{-.13,-.5,-.13},{.13,.3,.13}};
 const auto s=torchSupport(type);
 if(s.x){b.min[0]=s.x<0?-.5:-.06;b.max[0]=s.x<0?.06:.5;b.min[1]=-.5;}
 if(s.z){b.min[2]=s.z<0?-.5:-.06;b.max[2]=s.z<0?.06:.5;b.min[1]=-.5;}
 return b;
}
// Ray-box intersection preserves the cell traversal's forward interval and normal.
inline bool intersectTorch(BlockType type,GridPosition cell,const std::array<double,3>& origin,
 const std::array<double,3>& unit,double begin,double end,double& hit,GridPosition& normal) {
 auto b=torchBox(type);const int c[]{cell.x,cell.y,cell.z};
 double lo=begin,hi=end;
 for(int a=0;a<3;++a){
  const double mn=c[a]+b.min[a],mx=c[a]+b.max[a];
  if(unit[a]==0){if(origin[a]<mn||origin[a]>mx)return false;continue;}
  double t0=(mn-origin[a])/unit[a],t1=(mx-origin[a])/unit[a];int sign=-1;
  if(t0>t1){std::swap(t0,t1);sign=1;}
  if(t0>lo){lo=t0;normal={};if(a==0)normal.x=sign;else if(a==1)normal.y=sign;else normal.z=sign;}
  hi=std::min(hi,t1);if(lo>hi)return false;
 }
 hit=lo;return true;
}

