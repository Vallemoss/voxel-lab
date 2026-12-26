// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TorchGeometry.hpp"
#include <cmath>
namespace {
std::array<float,3> mount(std::array<float,3> p,BlockType t){
 if(t==BlockType::Torch)return p;
 const float along=-.30f+.24f*(p[1]+.5f);
 if(t==BlockType::TorchEast)p[0]+=along;
 if(t==BlockType::TorchWest)p[0]-=along;
 if(t==BlockType::TorchSouth)p[2]+=along;
 if(t==BlockType::TorchNorth)p[2]-=along;
 return p;
}
void box(std::vector<TorchVertex>& out,BlockType type,std::array<float,3> low,std::array<float,3> high,unsigned tile,bool mounted=true){
 const float a=low[0],b=high[0],c=low[1],d=high[1],e=low[2],f=high[2];
 using P=std::array<float,3>;
 const std::array<std::array<P,4>,6> faces{{
  {{P{b,c,f},P{b,c,e},P{b,d,e},P{b,d,f}}},{{P{a,c,e},P{a,c,f},P{a,d,f},P{a,d,e}}},
  {{P{a,d,f},P{b,d,f},P{b,d,e},P{a,d,e}}},{{P{a,c,e},P{b,c,e},P{b,c,f},P{a,c,f}}},
  {{P{a,c,f},P{b,c,f},P{b,d,f},P{a,d,f}}},{{P{b,c,e},P{a,c,e},P{a,d,e},P{b,d,e}}}
 }};
 const P normals[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
 for(unsigned n=0;n<6;++n)for(unsigned i:{0u,1u,2u,2u,3u,0u}){
  auto p=mounted?mount(faces[n][i],type):faces[n][i];
  const float u=((tile%2)*16.f+.5f+(i==1||i==2?15.f:0.f))/32;
  const float v=((tile/2)*16.f+.5f+(i>=2?0.f:15.f))/32;
  out.push_back({p[0],p[1],p[2],u,v,normals[n][0],normals[n][1],normals[n][2]});
 }
}
}
std::array<float,3> torchFlameCenter(BlockType t){return mount({0,.23f,0},t);}
std::vector<TorchVertex> buildTorchBody(BlockType t){
 std::vector<TorchVertex> v;if(!isTorch(t))return v;
 box(v,t,{-.05f,-.5f,-.05f},{.05f,-.04f,.05f},0);
 box(v,t,{-.11f,-.06f,-.11f},{.11f,.23f,.11f},2);
 box(v,t,{-.08f,-.18f,-.08f},{.08f,-.12f,.08f},3);
 for(int i=0;i<3;++i)box(v,t,{-.125f,-.04f+i*.065f,-.125f},{.125f,.003f+i*.065f,.125f},1);
 if(t!=BlockType::Torch){
  const auto d=torchSupport(t);
  if(d.x)box(v,t,{d.x<0?-.5f:.24f,-.32f,-.065f},{d.x<0?-.24f:.5f,-.23f,.065f},3,false);
  else box(v,t,{-.065f,-.32f,d.z<0?-.5f:.24f},{.065f,-.23f,d.z<0?-.24f:.5f},3,false);
 }
 return v;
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
