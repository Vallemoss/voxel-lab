// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "HorizonMesh.hpp"
#include "CaveColumnCache.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "terrain/TerrainRegions.hpp"
#include <array>
#include <algorithm>
namespace {
using P=std::array<float,3>;
void add(HorizonMesh& mesh,unsigned n,BlockType type,float a,float b,float c,float d,float e,float f){
 std::array<P,4> points;
 switch(n){
 case 0:points={P{b,c,f},P{b,c,e},P{b,d,e},P{b,d,f}};break;
 case 1:points={P{a,c,e},P{a,c,f},P{a,d,f},P{a,d,e}};break;
 case 2:points={P{a,d,f},P{b,d,f},P{b,d,e},P{a,d,e}};break;
 case 3:points={P{a,c,e},P{b,c,e},P{b,c,f},P{a,c,f}};break;
 case 4:points={P{a,c,f},P{b,c,f},P{b,d,f},P{a,d,f}};break;
 default:points={P{b,c,e},P{a,c,e},P{a,d,e},P{b,d,e}};break;
 }
 auto start=mesh.vertices.size();unsigned layer=blockFaceLayer(type,n);
 for(unsigned i=0;i<4;++i){auto p=points[i];mesh.vertices.push_back({p[0],p[1],p[2],float(i==1||i==2)*4,float(i>=2)*4,n|(layer<<3)});includePoint(mesh.bounds,{p[0],p[1],p[2]});}
 for(unsigned i:{0u,1u,2u,2u,3u,0u})mesh.indices.push_back(std::uint32_t(start+i));
}
bool column(const TerrainSettings& settings,int x,int z,std::array<BlockType,513>& out,const TerrainRegionSet* source,CaveColumnCache* cache,bool& hit){
 hit=false;
 if(cache){if(!cache->sample(settings,x,z,out,hit))return false;}
 else if(!sampleTerrainRange(settings,x,z,-256,out))return false;
 for(int base=-256;base<=256;base+=16){
  TerrainColumn cells;const Chunk* stored=nullptr;const auto address=splitBlockPosition({x,base,z});auto region=splitChunkPosition(address.chunk).region;
  if(source)for(const auto* map:{&source->active.regions,&source->inactive})if(auto found=map->find({region.x,region.y,region.z});found!=map->end()){stored=findRegionChunk(found->second,address.chunk);if(stored)break;}
  if(stored){for(int y=0;y<16;++y)cells[y]=getChunkBlock(*stored,address.local.x,y,address.local.z);}
  if(stored)for(int y=0;y<16&&base+y<=256;++y)out[base+y+256]=cells[y];
 }
 return true;
}
}
HorizonMesh buildCaveHorizonMesh(const TerrainSettings& settings,int cx,int cz,const TerrainRegionSet* source,CaveColumnCache* cache){
 HorizonMesh mesh;mesh.chunkX=cx;mesh.chunkZ=cz;mesh.step=4;mesh.volumetric=true;
 if(source&&(source->settings.seed!=settings.seed||source->settings.profile!=settings.profile||source->settings.minimumSurfaceY!=settings.minimumSurfaceY||source->settings.maximumSurfaceY!=settings.maximumSurfaceY))return mesh;
 auto bx=std::int64_t(cx)*16,bz=std::int64_t(cz)*16;
 if(!hasSignedTerrain(settings.profile)||!validTerrainSettings(settings)||bx-4<INT32_MIN||bz-4<INT32_MIN||bx+20>INT32_MAX||bz+20>INT32_MAX)return mesh;
 constexpr int levels=129,pitch=6;
 std::array<BlockType,pitch*pitch*(levels+2)> cells{};
 auto at=[&](int x,int y,int z)->BlockType&{return cells[((y+1)*pitch+z+1)*pitch+x+1];};
 for(int z=-1;z<=4;++z)for(int x=-1;x<=4;++x){
  std::array<BlockType,513> native;
  bool hit=false;
  if(!column(settings,int(bx)+x*4+2,int(bz)+z*4+2,native,source,cache,hit))return mesh;
  mesh.generatedColumnCacheHits+=hit;
  ++mesh.columnsSampled;
  for(int y=0;y<levels;++y){
   BlockType type=BlockType::Air;
   for(int j=0;j<4&&y*4+j<=512;++j)if(isOpaqueFullCube(native[y*4+j])||isFluid(native[y*4+j]))type=native[y*4+j];
   at(x,y,z)=type;
  }
 }
 constexpr std::array<std::array<int,3>,6> steps{{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
 for(int y=0;y<levels;++y)for(int z=0;z<4;++z)for(int x=0;x<4;++x){
  auto type=at(x,y,z);if(type==BlockType::Air)continue;
  for(unsigned n=0;n<6;++n){auto v=steps[n];if(at(x+v[0],y+v[1],z+v[2])!=BlockType::Air)continue;
   add(mesh,n,type,x*4-.5f,(x+1)*4-.5f,y*4-256.5f,std::min((y+1)*4-256.5f,256.5f),z*4-.5f,(z+1)*4-.5f);
  }
 }
 mesh.ready=mesh.vertices.size()<65536;return mesh;
}
