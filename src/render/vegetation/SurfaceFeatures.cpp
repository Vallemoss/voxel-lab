// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "SurfaceFeatures.hpp"
#ifdef VOXEL_STUDIO_RECIPES
#include "terrain/recipe/Study.hpp"
#endif

#include "render/SceneSpace.hpp"
#include "terrain/GeologyHabitat.hpp"
#include <cmath>
#include <limits>
namespace {
std::uint32_t mix(std::uint32_t value){value^=value>>16;value*=0x7feb352du;value^=value>>15;value*=0x846ca68bu;return value^(value>>16);}
void quad(PlantGeometry& g,std::array<std::array<float,3>,4> p,float u0,float u1,float v0,float v1,unsigned material,unsigned normal){
 auto first=std::uint32_t(g.vertices.size());const std::array<std::array<float,2>,4> uv{{{u0,v0},{u1,v0},{u1,v1},{u0,v1}}};
 for(int i=0;i<4;++i)g.vertices.push_back({p[i][0],p[i][1],p[i][2],uv[i][0],uv[i][1],normal|(material<<3)});
 for(unsigned index:{0u,1u,2u,2u,3u,0u})g.indices.push_back(first+index);
}
void relief(PlantGeometry& g,const std::vector<unsigned char>& layers,unsigned layer,float offset,bool volume){
 using P=std::array<float,3>;
 if(!volume){
  quad(g,{P{-.5f,offset,0},P{.5f,offset,0},P{.5f,offset+1,0},P{-.5f,offset+1,0}},0,1,0,1,layer,4);
  quad(g,{P{0,offset,.5f},P{0,offset,-.5f},P{0,offset+1,-.5f},P{0,offset+1,.5f}},0,1,0,1,layer,0);return;
 }
 constexpr int n=16;constexpr float d=1.0f/32;
 auto opaque=[&](int x,int y){return layers[(layer*n*n+y*n+x)*4+3]>=128;};
 for(int y=0;y<n;++y)for(int x=0;x<n;){
  if(!opaque(x,y)){++x;continue;}int first=x;while(x<n&&opaque(x,y))++x;
  const float u0=first/16.0f,u1=x/16.0f,v0=y/16.0f,v1=(y+1)/16.0f;
  float a=u0-.5f,b=u1-.5f,c=offset+v0,e=offset+v1;
  for(int rotated=0;rotated<2;++rotated){
   auto emit=[&](std::array<P,4> p,unsigned normal){if(rotated){for(auto& q:p){auto t=q[0];q[0]=q[2];q[2]=-t;}constexpr unsigned normals[]{5,4,2,3,0,1};normal=normals[normal];}quad(g,p,u0,u1,v0,v1,layer,normal);};
   emit({P{a,c,d},P{b,c,d},P{b,e,d},P{a,e,d}},4);
   emit({P{b,c,-d},P{a,c,-d},P{a,e,-d},P{b,e,-d}},5);
   emit({P{b,c,d},P{b,c,-d},P{b,e,-d},P{b,e,d}},0);
   emit({P{a,c,-d},P{a,c,d},P{a,e,d},P{a,e,-d}},1);
   emit({P{a,e,d},P{b,e,d},P{b,e,-d},P{a,e,-d}},2);
   emit({P{a,c,-d},P{b,c,-d},P{b,c,d},P{a,c,d}},3);
  }
 }
}
}
PlantGeometry buildPlantGeometry(const std::vector<unsigned char>& layers,unsigned kind,bool volumetric){
 PlantGeometry result;if(kind>=5||layers.size()<69*16*16*4)return result;
 const unsigned layer=kind==0?16:kind==1?17:17+kind;
 relief(result,layers,layer,0,volumetric);if(kind==1)relief(result,layers,18,1,volumetric);return result;
}
std::array<std::vector<PlantInstance>,5> gatherSurfacePlants(const TerrainRegionSet& source,const std::array<double,3>& eye,int radius,PlantPlacementCache* placements){
 std::array<std::vector<PlantInstance>,5> result;
 if(radius<1||radius>128)return result;
 for(double c:eye)if(!std::isfinite(c)||c<INT32_MIN+1024.0||c>INT32_MAX-1024.0)return result;
 if(placements){auto& old=placements->settings;auto& now=source.settings;
  if(!old||old->seed!=now.seed||old->profile!=now.profile||old->minimumSurfaceY!=now.minimumSurfaceY||old->maximumSurfaceY!=now.maximumSurfaceY){placements->cells.clear();old=now;}}
 const int cx=int(std::floor(eye[0]+.5)),cz=int(std::floor(eye[2]+.5));
 const int x0=int(std::floor((cx-radius)/4.0)),x1=int(std::floor((cx+radius)/4.0));
 const int z0=int(std::floor((cz-radius)/4.0)),z1=int(std::floor((cz+radius)/4.0));
 if(placements){for(auto it=placements->cells.begin();it!=placements->cells.end();)if(it->first[0]<x0||it->first[0]>x1||it->first[1]<z0||it->first[1]>z1)it=placements->cells.erase(it);else ++it;}
 for(int tz=z0;tz<=z1;++tz)for(int tx=x0;tx<=x1;++tx){
  const auto hash=mix(source.settings.seed^std::uint32_t(tx)*0x9e3779b9u^std::uint32_t(tz)*0x85ebca6bu);
#ifdef VOXEL_STUDIO_RECIPES
  auto study=studio::study(source.settings);
  if(!study)
#endif
  if(hash&1)continue;
  int x=tx*4+int((hash>>4)&3),z=tz*4+int((hash>>8)&3);
#ifdef VOXEL_STUDIO_RECIPES
  if(study){x=tx*4;z=tz*4;}
#endif
  if((x-cx)*(x-cx)+(z-cz)*(z-cz)>radius*radius)continue;
  std::optional<PlantPlacement> placement;bool found=false;
  if(placements)if(auto it=placements->cells.find({tx,tz});it!=placements->cells.end()){placement=it->second;found=true;++placements->hits;}
  if(!found){
   int height;if(!sampleTerrainHeight(source.settings,x,z,height)||std::abs(height-eye[1])>160)continue;
   const int habitat=
#ifdef VOXEL_STUDIO_RECIPES
    study?studio::plantKind(study->recipe,study->sample(x,z),study->wx(x),study->wz(z)):
#endif
    isGeologicalTerrain(source.settings.profile)?geologyPlantKind(source.settings.seed,x,z,height,hash,isRefinedGeology(source.settings.profile),hasCoast(source.settings.profile),source.settings.profile==TerrainProfile::GeologyV9?5:source.settings.profile==TerrainProfile::GeologyV8?4:source.settings.profile==TerrainProfile::GeologyV7?3:source.settings.profile==TerrainProfile::GeologyV6?2:source.settings.profile==TerrainProfile::GeologyV5?1:0):0;
   if(habitat>=0&&habitat<5&&readTerrainVisualCell(source,{x,height,z},height)==BlockType::Grass&&readTerrainVisualCell(source,{x,height+1,z},height)==BlockType::Air&&readTerrainVisualCell(source,{x,height+2,z},height)==BlockType::Air){
    unsigned choice=(hash>>20)&31,kind=isGeologicalTerrain(source.settings.profile)?unsigned(habitat):choice<26?0:choice<31?1:2+(hash>>25)%3;
    auto origin=worldToRenderPoint({x+((hash>>12)&15)/64.0-.12,height+.5,z+((hash>>16)&15)/64.0-.12});
    placement=PlantPlacement{kind,height,{float(origin[0]),float(origin[1]),float(origin[2])}};
   }
   if(placements){placements->cells[{tx,tz}]=placement;++placements->misses;}
  }
  if(placement&&std::abs(placement->height-eye[1])<=160)result[placement->kind].push_back(placement->instance);
 }
 return result;
}
void invalidatePlantPlacement(PlantPlacementCache& cache,GridPosition block){
 cache.cells.erase({int(std::floor(block.x/4.0)),int(std::floor(block.z/4.0))});
}
