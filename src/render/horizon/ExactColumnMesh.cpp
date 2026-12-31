// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "render/lighting/SkyColumn.hpp"
#include "HorizonMesh.hpp"
#include "CaveColumnCache.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "terrain/TerrainRegions.hpp"
#include "render/water/FluidFace.hpp"
#include <algorithm>
#include <array>
#include <climits>
#include <chrono>
namespace {
using Point=std::array<float,3>;
void quad(HorizonMesh& mesh,unsigned normal,unsigned layer,float x0,float x1,float y0,float y1,float z0,float z1,unsigned sky=16){
 std::array<Point,4> points;
 switch(normal){
 case 0:points={Point{x1,y0,z1},Point{x1,y0,z0},Point{x1,y1,z0},Point{x1,y1,z1}};break;
 case 1:points={Point{x0,y0,z0},Point{x0,y0,z1},Point{x0,y1,z1},Point{x0,y1,z0}};break;
 case 2:points={Point{x0,y1,z1},Point{x1,y1,z1},Point{x1,y1,z0},Point{x0,y1,z0}};break;
 case 3:points={Point{x0,y0,z0},Point{x1,y0,z0},Point{x1,y0,z1},Point{x0,y0,z1}};break;
 case 4:points={Point{x0,y0,z1},Point{x1,y0,z1},Point{x1,y1,z1},Point{x0,y1,z1}};break;
 default:points={Point{x1,y0,z0},Point{x0,y0,z0},Point{x0,y1,z0},Point{x1,y1,z0}};break;
 }
 const float width=normal<2?z1-z0:x1-x0,height=layer==14||layer==15?1.f:normal==2||normal==3?z1-z0:y1-y0;
 const auto first=std::uint32_t(mesh.vertices.size());
 for(unsigned i=0;i<4;++i){const auto v=points[i];mesh.vertices.push_back({v[0],v[1],v[2],i==1||i==2?width:0,i>=2?height:0,normal|(layer<<3)|(sky<16?(1u<<15)|(sky<<11):0)});includePoint(mesh.bounds,{v[0],v[1],v[2]});}
 for(unsigned i:{0u,1u,2u,2u,3u,0u})mesh.indices.push_back(first+i);
}
}
HorizonMesh buildExactColumnMesh(const TerrainSettings& settings,int cx,int cz,const TerrainRegionSet* source,CaveColumnCache* cache,ColumnTimings* times){
 using Clock=std::chrono::steady_clock;
 auto mark=times?Clock::now():Clock::time_point{};
 auto elapsed=[&](){
  auto now=Clock::now();
  double ms=std::chrono::duration<double,std::milli>(now-mark).count();
  mark=now;
  return ms;
 };
 HorizonMesh mesh;mesh.chunkX=cx;mesh.chunkZ=cz;mesh.step=1;mesh.volumetric=true;mesh.exactVoxels=true;
 const auto bx=std::int64_t(cx)*16,bz=std::int64_t(cz)*16;
 if(!validTerrainSettings(settings)||bx-1<INT_MIN||bz-1<INT_MIN||bx+16>INT_MAX||bz+16>INT_MAX)return mesh;
 if(source&&(source->settings.seed!=settings.seed||source->settings.profile!=settings.profile||source->settings.minimumSurfaceY!=settings.minimumSurfaceY||source->settings.maximumSurfaceY!=settings.maximumSurfaceY))return mesh;
 constexpr int Side=18,Height=515;
 std::vector<BlockType> cells(Side*Side*Height,BlockType::Air);
 auto at=[&](int x,int y,int z)->BlockType&{return cells[std::size_t(x+1)+Side*(std::size_t(z+1)+Side*std::size_t(y+257))];};
 for(int z=-1;z<=16;++z)for(int x=-1;x<=16;++x){
  std::array<BlockType,513> column;bool hit=false;
  // Adjacent tiles only reuse the two outer rings (the halo and its neighbour).
  const bool shared=x<=0||x>=15||z<=0||z>=15;
  if(cache&&shared){if(!cache->sample(settings,int(bx+x),int(bz+z),column,hit))return mesh;}
  else if(!sampleTerrainRange(settings,int(bx+x),int(bz+z),-256,column))return mesh;
  ++mesh.columnsSampled;mesh.generatedColumnCacheHits+=hit;
  for(int y=-256;y<=256;++y)at(x,y,z)=column[y+256];
 }
 if(times)times->sampleMs=elapsed();
 if(source)for(const auto* regions:{&source->active.regions,&source->inactive})for(const auto& [key,region]:*regions){
  const auto rx=std::int64_t(key[0])*32,ry=std::int64_t(key[1])*32,rz=std::int64_t(key[2])*32;
  if(rx+31<bx-1||rx>bx+16||rz+31<bz-1||rz>bz+16||ry+31<-256||ry>256)continue;
  for(int z=int(std::max(bz-1,rz)-bz);z<=int(std::min(bz+16,rz+31)-bz);++z)
  for(int y=int(std::max<std::int64_t>(-256,ry));y<=int(std::min<std::int64_t>(256,ry+31));++y)
  for(int x=int(std::max(bx-1,rx)-bx);x<=int(std::min(bx+16,rx+31)-bx);++x)at(x,y,z)=getRegionBlock(region,int(bx+x),y,int(bz+z));
 }
 if(times)times->overlayMs=elapsed();
 auto result=meshExactCells(std::move(mesh),cells);
 if(times)times->meshMs=elapsed();
 return result;
}

HorizonMesh meshExactCells(HorizonMesh mesh,const std::vector<BlockType>& cells){
 constexpr int Side=18;
 if(cells.size()!=Side*Side*515||!mesh.vertices.empty()||!mesh.indices.empty())return {};
 auto at=[&](int x,int y,int z){return cells[std::size_t(x+1)+Side*(std::size_t(z+1)+Side*std::size_t(y+257))];};
 std::array<int,18*18> roofs;roofs.fill(-257);
 for(int z=-1;z<=16;++z)for(int x=-1;x<=16;++x){
  roofs[x+1+18*(z+1)]=highestSkyBlock(256,[&](int y){return BlockQuery{BlockQueryStatus::Available,at(x,y,z)};});
 }
 // A face can receive daylight through the mouth of an overhang even before
 // any camera-local light volume has visited the column.
 const auto direct=[&](int x,int y,int z,unsigned normal){
  constexpr int offsets[][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
  x+=offsets[normal][0];y+=offsets[normal][1];z+=offsets[normal][2];
  auto exposed=[&](int i,int j){return skyExposure(roofs[i+1+18*(j+1)],y)==SkyExposure::Direct;};
  if(exposed(x,z))return 15u;
  if(y<-256 || y>256 || blocksDaylight(at(x,y,z)))return 0u;
  unsigned best=0;
  for(int axis:{0,1,4,5}){
   int i=x,j=z;
   for(int distance=1;distance<15-int(best);++distance){
    i+=offsets[axis][0];j+=offsets[axis][2];
    if(i< -1||i>16||j< -1||j>16||blocksDaylight(at(i,y,j)))break;
    if(exposed(i,j)){best=15-distance;break;}
   }
  }
  return best;
 };
 constexpr std::array<std::array<int,3>,6> delta{{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
 // Greedy rectangles merge only identical coplanar material faces. No height resampling.
 // Inspect complete slices including the halo. A leaf or cave breaks full cover.
 std::array<bool,515> closed{},occupied{},wet{};
 for(int slice=0;slice<515;++slice){
  bool solid=true,any=false,fluid=false;
  for(int k=0;k<Side*Side;++k){
   const auto t=cells[slice*Side*Side+k];
   solid&=blocksDaylight(t);
   any|=isOpaqueFullCube(t);
   fluid|=isFluid(t);
  }
  closed[slice]=solid;
  occupied[slice]=any;
  wet[slice]=fluid;
 }
 std::array<bool,513> exposed{};
 for(int i=0;i<513;++i)
  exposed[i]=occupied[i+1]&&!(closed[i]&&closed[i+1]&&closed[i+2]);
 std::vector<unsigned> mask(16*513);
 for(unsigned normal=0;normal<6;++normal){
  const int planes=normal==2||normal==3?513:16,vSize=normal==2||normal==3?16:513;
  for(int plane=0;plane<planes;++plane){
   const bool verticalNormal=normal==2||normal==3;
   if(verticalNormal&&!exposed[plane])continue;
   for(int v=0;v<vSize;++v){
    if(!verticalNormal&&!exposed[v]){
     std::fill_n(mask.begin()+16*v,16,0u);
     continue;
    }
    for(int u=0;u<16;++u){
    const int x=normal<2?plane:u,y=normal==2||normal==3?plane-256:v-256,z=normal<2?u:normal==2||normal==3?v:plane;
    const auto type=at(x,y,z);const auto d=delta[normal];
    mask[u+16*v]=isOpaqueFullCube(type)&&!hidesFace(type,at(x+d[0],y+d[1],z+d[2]))?(blockFaceLayer(type,normal)+1)|((direct(x,y,z,normal)+1)<<8):0;
    }
   }
   for(int v=0;v<vSize;++v){
    if(!verticalNormal&&!exposed[v])continue;
    for(int u=0;u<16;){
    const unsigned material=mask[u+16*v];if(!material){++u;continue;}int width=1,height=1;
    while(u+width<16&&mask[u+width+16*v]==material)++width;
    for(;v+height<vSize;++height){bool same=true;for(int i=0;i<width;++i)same&=mask[u+i+16*(v+height)]==material;if(!same)break;}
    const float x0=normal<2?plane-.5f:u-.5f,x1=normal<2?plane+.5f:u+width-.5f;
    const float y0=normal==2||normal==3?plane-256.5f:v-256.5f,y1=normal==2||normal==3?plane-255.5f:v+height-256.5f;
    const float z0=normal<2?u-.5f:normal==2||normal==3?v-.5f:plane-.5f,z1=normal<2?u+width-.5f:normal==2||normal==3?v+height-.5f:plane+.5f;
    quad(mesh,normal,(material&255u)-1,x0,x1,y0,y1,z0,z1,(material>>8)-1);
    for(int j=0;j<height;++j)for(int i=0;i<width;++i)mask[u+i+16*(v+j)]=0;
    u+=width;
    }
   }
  }
 }
 for(int y=-256;y<=256;++y)if(wet[y+257])for(int z=0;z<16;++z)for(int x=0;x<16;++x){
  const auto type=at(x,y,z);if(!isFluid(type))continue;
  const float height=float(fluidHeight(type,at(x,y+1,z)));
  for(unsigned normal=0;normal<6;++normal){const auto d=delta[normal];const auto neighbor=at(x+d[0],y+d[1],z+d[2]);
   if(occludesFluidFace(type,neighbor,normal,height))continue;
   float low=0;const bool same=isWater(type)?isWater(neighbor):neighbor==type;
   if(same){if(normal==2||normal==3||type==BlockType::Lava)continue;low=float(fluidHeight(neighbor,at(x+d[0],y+1,z+d[2])));if(low>=height)continue;}
   quad(mesh,normal,blockFaceLayer(type,normal),x-.5f,x+.5f,y-.5f+low,y-.5f+height,z-.5f,z+.5f,direct(x,y,z,normal));
  }
 }
 mesh.ready=true;return mesh;
}
