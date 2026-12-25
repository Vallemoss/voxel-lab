// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "FluidSurface.hpp"
#include "BlockMaterials.hpp"
#include <algorithm>
namespace {
constexpr std::array<GridPosition,7> Steps{{{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
using P=std::array<float,3>;
void face(FluidMeshData& mesh,int x,int y,int z,unsigned normal,BlockType type){
 float a=x-.5f,b=x+.5f,c=y-.5f,d=y+.5f,e=z-.5f,f=z+.5f;
 std::array<P,4> points{};
 switch(normal){
 case 0:points={P{b,c,f},P{b,c,e},P{b,d,e},P{b,d,f}};break;
 case 1:points={P{a,c,e},P{a,c,f},P{a,d,f},P{a,d,e}};break;
 case 2:points={P{a,d,f},P{b,d,f},P{b,d,e},P{a,d,e}};break;
 case 3:points={P{a,c,e},P{b,c,e},P{b,c,f},P{a,c,f}};break;
 case 4:points={P{a,c,f},P{b,c,f},P{b,d,f},P{a,d,f}};break;
 case 5:points={P{b,c,e},P{a,c,e},P{a,d,e},P{b,d,e}};break;
 }
 auto first=std::uint32_t(mesh.vertices.size());
 const unsigned layer=blockFaceLayer(type,normal);
 for(unsigned i=0;i<4;++i){auto p=points[i];mesh.vertices.push_back({p[0],p[1],p[2],float(i==1||i==2),float(i>=2),normal|(layer<<3)});}
 for(unsigned i:{0u,1u,2u,2u,3u,0u})mesh.indices.push_back(first+i);
}
}
FluidMeshData buildFluidSurface(const TerrainRegionSet& source,GridPosition key,TerrainVisualCache* cache){
 FluidMeshData result;
 for(int c:{key.x,key.y,key.z})if(c<INT32_MIN/16+1||c>INT32_MAX/16-1)return result;
 std::array<Chunk,7> chunks;
 if(!readTerrainVisualChunk(source,key,chunks[0],cache))return result;
 if(std::none_of(chunks[0].blocks.begin(),chunks[0].blocks.end(),isFluid)){result.ready=true;return result;}
 for(unsigned i=1;i<7;++i){auto d=Steps[i];if(!readTerrainVisualChunk(source,{key.x+d.x,key.y+d.y,key.z+d.z},chunks[i],cache))return result;}
 for(auto type:{BlockType::Water,BlockType::Lava}){
  auto begin=result.indices.size();
  for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
   if(getChunkBlock(chunks[0],x,y,z)!=type)continue;
   for(unsigned n=0;n<6;++n){
    auto d=Steps[n+1];int nx=x+d.x,ny=y+d.y,nz=z+d.z;
    auto neighbor=isInsideChunk(nx,ny,nz)?getChunkBlock(chunks[0],nx,ny,nz):getChunkBlock(chunks[n+1],(nx+16)%16,(ny+16)%16,(nz+16)%16);
    if(neighbor==type||isOpaqueFullCube(neighbor))continue;
    // Water/lava contact is owned by lava, avoiding coplanar duplicate interfaces.
    if(type==BlockType::Water&&neighbor==BlockType::Lava)continue;
    face(result,x,y,z,n,type);
   }
  }
  if(type==BlockType::Water)result.waterIndices=result.indices.size()-begin;else result.lavaIndices=result.indices.size()-begin;
 }
 result.ready=true;return result;
}
