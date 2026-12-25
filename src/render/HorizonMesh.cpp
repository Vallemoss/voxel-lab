// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "HorizonMesh.hpp"
#include "BlockMaterials.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/ViewDistance.hpp"
#include "terrain/TerrainRegions.hpp"
#include <algorithm>
#include <limits>
#include <array>
namespace {
void face(HorizonMesh& m,int direction,unsigned material,float x0,float x1,float y0,float y1,float z0,float z1) {
 using P=std::array<float,3>;std::array<P,4> p{};
 switch(direction){
 case 0:p={P{x1,y0,z1},P{x1,y0,z0},P{x1,y1,z0},P{x1,y1,z1}};break;
 case 1:p={P{x0,y0,z0},P{x0,y0,z1},P{x0,y1,z1},P{x0,y1,z0}};break;
 case 2:p={P{x0,y1,z1},P{x1,y1,z1},P{x1,y1,z0},P{x0,y1,z0}};break;
 case 4:p={P{x0,y0,z1},P{x1,y0,z1},P{x1,y1,z1},P{x0,y1,z1}};break;
 case 5:p={P{x1,y0,z0},P{x0,y0,z0},P{x0,y1,z0},P{x1,y1,z0}};break;
 default:return;
 }
 const float width=direction<2?z1-z0:x1-x0,height=direction==2?z1-z0:y1-y0;
 const std::array<std::array<float,2>,4> uv{{{0,0},{width,0},{width,height},{0,height}}};
 const auto first=m.vertices.size();
 for(int i=0;i<4;++i){auto v=p[i];m.vertices.push_back({v[0],v[1],v[2],uv[i][0],uv[i][1],unsigned(direction)|(material<<3)});includePoint(m.bounds,{v[0],v[1],v[2]});}
 for(unsigned index:{0u,1u,2u,2u,3u,0u})m.indices.push_back(static_cast<std::uint16_t>(first+index));
}
void wall(HorizonMesh& m,int dir,const HorizonColumn& c,int neighbor,bool edge,float x0,float x1,float z0,float z1) {
 float top=c.height+0.5f,bottom=(edge?WorldMinimumY-0.5f:neighbor+0.5f);
 if(top<=bottom)return;
 if(isFluid(c.type)){face(m,dir,blockFaceLayer(c.type,unsigned(dir)),x0,x1,std::max(bottom,top-1),top,z0,z1);if(bottom<top-1)face(m,dir,3,x0,x1,bottom,top-1,z0,z1);return;}
 if(c.type!=BlockType::Grass&&c.type!=BlockType::Dirt){face(m,dir,blockFaceLayer(c.type,unsigned(dir)),x0,x1,bottom,top,z0,z1);return;}
 const float soil=std::max(bottom,top-1);
 face(m,dir,c.type==BlockType::Grass?0u:2u,x0,x1,soil,top,z0,z1);
 const float rock=std::max(bottom,top-4);
 if(soil>rock)face(m,dir,2,x0,x1,rock,soil,z0,z1);
 if(rock>bottom)face(m,dir,3,x0,x1,bottom,rock,z0,z1);
}
}
bool sampleHorizonColumn(const TerrainSettings& settings,int x,int z,HorizonColumn& output,const TerrainRegionSet* source) {
 int top;if(!sampleTerrainHeight(settings,x,z,top))return false;
 const int bottom=hasSignedTerrain(settings.profile)?WorldMinimumY:0;
 std::vector<const Region*> stored;
 if(source){
  if(source->settings.seed!=settings.seed||source->settings.profile!=settings.profile||source->settings.minimumSurfaceY!=settings.minimumSurfaceY||source->settings.maximumSurfaceY!=settings.maximumSurfaceY)return false;
  const auto region=splitChunkPosition(splitBlockPosition({x,0,z}).chunk).region;
  for(const auto* map:{&source->active.regions,&source->inactive})
   for(const auto& [key,value]:*map)if(key[0]==region.x&&key[2]==region.z){
    stored.push_back(&value);
    top=std::max(top,int(std::int64_t(key[1])*32+31));
   }
  if(hasSignedTerrain(settings.profile))top=std::min(top,WorldMaximumY);
 }
 if(isLandscapeTerrain(settings.profile))top=std::max(top,SeaLevelY);
 int y=top;
 while(y>=bottom){
  const int base=splitBlockPosition({x,y,z}).chunk.y*ChunkSize;
  TerrainColumn cells;
  const auto blockAddress=splitBlockPosition({x,base,z});
  const auto regionAddress=splitChunkPosition(blockAddress.chunk);
  const Chunk* edited=nullptr;
  for(const auto* region:stored)if(samePosition(region->position,regionAddress.region)){edited=findRegionChunk(*region,blockAddress.chunk);break;}
  if(edited){for(int i=0;i<16;++i)cells[i]=edited->blocks[blockAddress.local.x+16*(blockAddress.local.z+16*i)];}
  else if(!sampleTerrainColumn(settings,{x,base,z},cells))return false;
  for(;y>=std::max(base,bottom);--y)if(cells[y-base]!=BlockType::Air){output={y,cells[y-base]};return true;}
 }
 return false;
}
HorizonMesh buildHorizonMesh(const TerrainSettings& settings,int cx,int cz,int step,const TerrainRegionSet* source) {
 HorizonMesh m;m.chunkX=cx;m.chunkZ=cz;m.step=step;
 if(!validTerrainSettings(settings)||(step!=1&&step!=2&&step!=4))return m;
 const auto bx=std::int64_t(cx)*16,bz=std::int64_t(cz)*16;
 if(bx-4<std::numeric_limits<int>::min()||bz-4<std::numeric_limits<int>::min()||bx+20>std::numeric_limits<int>::max()||bz+20>std::numeric_limits<int>::max())return m;
 const int n=16/step,pitch=n+2;std::vector<HorizonColumn> grid(pitch*pitch);
 auto at=[&](int x,int z)->HorizonColumn&{return grid[(z+1)*pitch+x+1];};
 for(int z=-1;z<=n;++z)for(int x=-1;x<=n;++x){
  if(!sampleHorizonColumn(settings,int(bx)+x*step+step/2,int(bz)+z*step+step/2,at(x,z),source))return m;
  ++m.columnsSampled;
 }
 m.vertices.reserve(n*n*4);m.indices.reserve(n*n*6);
 for(int z=0;z<n;++z)for(int x=0;x<n;++x){
  const auto c=at(x,z);const float x0=x*step-0.5f,x1=x0+step,z0=z*step-0.5f,z1=z0+step;
  face(m,2,blockFaceLayer(c.type,2),x0,x1,c.height+0.5f,c.height+0.5f,z0,z1);
  wall(m,0,c,at(x+1,z).height,x==n-1,x0,x1,z0,z1);
  wall(m,1,c,at(x-1,z).height,x==0,x0,x1,z0,z1);
  wall(m,4,c,at(x,z+1).height,z==n-1,x0,x1,z0,z1);
  wall(m,5,c,at(x,z-1).height,z==0,x0,x1,z0,z1);
 }
 m.ready=true;return m;
}
