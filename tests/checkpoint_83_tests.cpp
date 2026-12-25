// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/HorizonMesh.hpp"
#include <cassert>
#include <limits>
int main(){
 auto s=terrainPreset(TerrainProfile::Reaches,1337);
 for(int step:{1,2,4})for(int x:{-3,0,17}){
  auto m=buildHorizonMesh(s,x,-2,step);assert(m.ready && m.indices.size()%6==0&&m.vertices.size()<65536&&validBounds(m.bounds));
  for(auto i:m.indices)assert(i<m.vertices.size());
  for(auto v:m.vertices){assert(containsPoint(m.bounds,{v.x,v.y,v.z}));assert((v.flags>>3)<4);assert((v.flags&7)<6);}
  for(std::size_t i=0;i<m.indices.size();i+=3){
   auto a=m.vertices[m.indices[i]],b=m.vertices[m.indices[i+1]],c=m.vertices[m.indices[i+2]];
   const float nx=(b.y-a.y)*(c.z-a.z)-(b.z-a.z)*(c.y-a.y),ny=(b.z-a.z)*(c.x-a.x)-(b.x-a.x)*(c.z-a.z),nz=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
   int d=a.flags&7;assert((d==0?nx:d==1?-nx:d==2?ny:d==4?nz:-nz)>0);
  }
 }
 assert(!buildHorizonMesh(s,0,0,3).ready && !buildHorizonMesh(s,std::numeric_limits<int>::max(),0,4).ready);
 for(int x=-80;x<80;x+=7){HorizonColumn c;assert(sampleHorizonColumn(s,x,-11,c));BlockType t;assert(sampleTerrainBlock(s,{x,c.height,-11},t)&&t==c.type&&t!=BlockType::Air);}
}
