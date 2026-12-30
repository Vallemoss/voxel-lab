// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TorchGeometry.hpp"
#include <cmath>
#include "TorchModel.inc"
#include <algorithm>
#include <limits>
namespace {
using Point=std::array<float,3>;
Point yaw(Point p,BlockType type){
 switch(type){
 case BlockType::TorchSouth:return {-p[2],p[1],p[0]};
 case BlockType::TorchWest:return {-p[0],p[1],-p[2]};
 case BlockType::TorchNorth:return {p[2],p[1],-p[0]};
 default:return p;
 }
}
void append(std::vector<TorchVertex>& out,const torch_asset::Quad* quads,std::size_t count,BlockType type,Point offset={}){
 out.reserve(out.size()+count*6);
 for(std::size_t q=0;q<count;++q){
  Point points[4];for(int i=0;i<4;++i){const auto& p=quads[q].p[i];points[i]=yaw({p.x,p.y,p.z},type);}
  Point a,b;for(int i=0;i<3;++i){a[i]=points[1][i]-points[0][i];b[i]=points[2][i]-points[0][i];}
  Point n{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
  const float length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);for(auto& c:n)c/=length;
  for(unsigned i:{0u,1u,2u,2u,3u,0u}){
   const auto& p=points[i];const auto& uv=quads[q].p[i];
   out.push_back({p[0]+offset[0],p[1]+offset[1],p[2]+offset[2],uv.u,uv.v,n[0],n[1],n[2]});
  }
 }
}
}
std::array<float,3> torchFlameCenter(BlockType type){
 const auto* p=type==BlockType::Torch?torch_asset::floorAnchor:torch_asset::wallAnchor;
 return yaw({p[0],p[1],p[2]},type);
}
std::vector<TorchVertex> buildTorchBody(BlockType type){
 std::vector<TorchVertex> out;if(!isTorch(type))return out;
 if(type==BlockType::Torch)append(out,torch_asset::body,std::size(torch_asset::body),type);
 else append(out,torch_asset::wall,std::size(torch_asset::wall),type);
 return out;
}
std::vector<TorchVertex> buildTorchFlame(BlockType type,unsigned frame){
 std::vector<TorchVertex> out;if(!isTorch(type)||frame>=std::size(torch_asset::frames))return out;
 const auto range=torch_asset::frames[frame];
 // The authored flame is world-up. Wall pitch is already present only in the body.
 append(out,range.data,range.size,type,torchFlameCenter(type));return out;
}
TorchVisualBounds torchVisualBounds(){
 static const auto bounds=[](){
  TorchVisualBounds b{{100,100,100},{-100,-100,-100}};
  auto include=[&](const auto& vertices){for(const auto& p:vertices){const Point a{p.x,p.y,p.z};for(int i=0;i<3;++i){b.min[i]=std::min(b.min[i],a[i]);b.max[i]=std::max(b.max[i],a[i]);}}};
  include(buildTorchBody(BlockType::Torch));for(unsigned i=0;i<8;++i)include(buildTorchFlame(BlockType::Torch,i));return b;
 }();return bounds;
}
TorchHeldPose torchHeldPose(int width,int height){
 TorchHeldPose pose{.30f,-.24f,-.90f,.45f,-18.f};if(width<=0||height<=0)return pose;
 const auto bounds=torchVisualBounds();const float angle=pose.rollDegrees*3.14159265358979323846f/180;
 const float c=std::cos(angle),s=std::sin(angle),tangent=std::tan(22.5f*3.14159265358979323846f/180),aspect=float(width)/height;
 for(int attempt=0;attempt<32;++attempt){
  float xmin=-100,xmax=100,ymin=-100,ymax=100;
  for(int i=0;i<8;++i){
   const float x=(i&1)?bounds.max[0]:bounds.min[0],y=(i&2)?bounds.max[1]:bounds.min[1],z=((i&4)?bounds.max[2]:bounds.min[2])*pose.scale+pose.z;
   const float rx=(c*x-s*y)*pose.scale,ry=(s*x+c*y)*pose.scale;
   xmin=std::max(xmin,-.85f*aspect*tangent*(-z)-rx);xmax=std::min(xmax,.85f*aspect*tangent*(-z)-rx);
   ymin=std::max(ymin,-.78f*tangent*(-z)-ry);ymax=std::min(ymax,.85f*tangent*(-z)-ry);
  }
  if(xmin<=xmax&&ymin<=ymax){pose.x=std::clamp(pose.x,xmin,xmax);pose.y=std::clamp(pose.y,ymin,ymax);return pose;}
  pose.scale*=.9f;
 }
 return pose;
}
std::vector<TorchInstance> gatherWorldTorches(const World& w){
 std::vector<TorchInstance> out;
 for(const auto& [key,r]:w.regions){(void)key;
  for(int cy=0;cy<RegionHeight;++cy)for(int cz=0;cz<RegionDepth;++cz)for(int cx=0;cx<RegionWidth;++cx){
   const auto& c=r.chunks[cx+RegionWidth*(cz+RegionDepth*cy)];
   for(unsigned i=0;i<c.blocks.size();++i)if(isTorch(c.blocks[i])){
    const int x=i%16,z=(i/16)%16,y=i/256;
    out.push_back({{r.position.x*32+cx*16+x,r.position.y*32+cy*16+y,r.position.z*32+cz*16+z},c.blocks[i]});
   }
  }
 }
 return out;
}
