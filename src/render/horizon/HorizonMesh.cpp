// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "HorizonMesh.hpp"
#ifdef VOXEL_STUDIO_RECIPES
#include "terrain/recipe/Study.hpp"
#endif

#include "render/materials/BlockMaterials.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/GeologySoil.hpp"
#include "terrain/GeologyFields.hpp"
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
 for(unsigned index:{0u,1u,2u,2u,3u,0u})m.indices.push_back(static_cast<std::uint32_t>(first+index));
}
void wall(HorizonMesh& m,int dir,const HorizonColumn& c,int neighbor,float x0,float x1,float z0,float z1) {
 float top=c.height+0.5f,bottom=neighbor+0.5f;
 if(top<=bottom)return;
 if(isFluid(c.type)){face(m,dir,blockFaceLayer(c.type,unsigned(dir)),x0,x1,std::max(bottom,top-1),top,z0,z1);if(bottom<top-1)face(m,dir,3,x0,x1,bottom,top-1,z0,z1);return;}
 if(c.type!=BlockType::Grass&&c.type!=BlockType::Dirt){face(m,dir,blockFaceLayer(c.type,unsigned(dir)),x0,x1,bottom,top,z0,z1);return;}
 const float soil=std::max(bottom,top-1);
 face(m,dir,c.type==BlockType::Grass?0u:2u,x0,x1,soil,top,z0,z1);
 const float rock=std::max(bottom,top-std::max(1,c.soilDepth));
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

#ifdef VOXEL_STUDIO_RECIPES
 if(auto s=studio::study(settings))top=std::max(top,s->sample(x,z).water);
 else
#endif
 if(isGeologicalTerrain(settings.profile))top=std::max(top,geologyWaterHeight(sampleGeologyFields(settings,x,z),top));
 else if(isLandscapeTerrain(settings.profile))top=std::max(top,SeaLevelY);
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
  for(;y>=std::max(base,bottom);--y)if(isOpaqueFullCube(cells[y-base])||isFluid(cells[y-base])){output={y,cells[y-base]};if(isGeologicalTerrain(settings.profile))output.soilDepth=sampleGeologySoil(settings,x,z,y).depth;return true;}
 }
 return false;
}
HorizonMesh buildHorizonMesh(const TerrainSettings& settings,int cx,int cz,int step,const TerrainRegionSet* source) {
 HorizonMesh mesh;mesh.chunkX=cx;mesh.chunkZ=cz;mesh.step=step;
 if(!validTerrainSettings(settings)||(step!=1&&step!=2&&step!=4))return mesh;
 const auto bx=std::int64_t(cx)*16,bz=std::int64_t(cz)*16;
 if(bx-4<INT32_MIN||bz-4<INT32_MIN||bx+20>INT32_MAX||bz+20>INT32_MAX)return mesh;
 std::array<HorizonColumn,18*18> samples{};std::array<bool,18*18> sampled{};
 bool valid=true;
 auto sample=[&](int x,int z)->HorizonColumn {
  const int index=(z+1)*18+x+1;
  if(!sampled[index]){
   valid&=sampleHorizonColumn(settings,int(bx)+x,int(bz)+z,samples[index],source);
   sampled[index]=true;++mesh.columnsSampled;
  }
  return samples[index];
 };
 struct Patch {int x,z,w,d;HorizonColumn column;};
 std::vector<Patch> patches;patches.reserve(256);
 std::array<HorizonColumn,256> grid{};
 auto patch=[&](int x,int z,int w,int d){
  auto column=sample(x+w/2,z+d/2);patches.push_back({x,z,w,d,column});
  for(int zz=z;zz<z+d;++zz)for(int xx=x;xx<x+w;++xx)grid[zz*16+xx]=column;
 };
 std::vector<int> edges{0,1};for(int p=1+step;p<15;p+=step)edges.push_back(p);edges.push_back(15);edges.push_back(16);
 for(std::size_t zi=0;zi+1<edges.size();++zi)for(std::size_t xi=0;xi+1<edges.size();++xi){
  int x=edges[xi],z=edges[zi],w=edges[xi+1]-x,d=edges[zi+1]-z;
  if(x==0||x+w==16){for(int j=z;j<z+d;++j)patch(x,j,w,1);}
  else if(z==0||z+d==16){for(int i=x;i<x+w;++i)patch(i,z,1,d);}
  else patch(x,z,w,d);
 }
 if(!valid)return mesh;
 auto at=[&](int x,int z){return x<0||x>=16||z<0||z>=16?sample(x,z):grid[z*16+x];};
 for(auto p:patches){
  const float x0=p.x-.5f,x1=x0+p.w,z0=p.z-.5f,z1=z0+p.d;
  face(mesh,2,blockFaceLayer(p.column.type,2),x0,x1,p.column.height+.5f,p.column.height+.5f,z0,z1);
  for(int dir:{0,1,4,5}){
   int length=dir<2?p.d:p.w;
   for(int begin=0;begin<length;){
    auto neighbor=[&](int i){return dir==0?at(p.x+p.w,p.z+i).height:dir==1?at(p.x-1,p.z+i).height:dir==4?at(p.x+i,p.z+p.d).height:at(p.x+i,p.z-1).height;};
    int height=neighbor(begin),end=begin+1;while(end<length&&neighbor(end)==height)++end;
    const float a=begin,b=end;
    wall(mesh,dir,p.column,height,dir<2?x0:x0+a,dir<2?x1:x0+b,dir<2?z0+a:z0,dir<2?z0+b:z1);
    begin=end;
   }
  }
 }
 mesh.ready=valid;return mesh;
}
