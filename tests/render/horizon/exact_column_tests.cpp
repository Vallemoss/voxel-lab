// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "TestHarness.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include "render/horizon/HorizonWorker.hpp"
#include "render/horizon/HorizonFog.hpp"
#include <cassert>
#include <cmath>
#include <set>
#include <tuple>
#include <algorithm>
namespace {
using Face=std::tuple<int,int,int,unsigned,unsigned>;
void expand(std::set<Face>& faces,const std::vector<HorizonVertex>& vertices){
 for(std::size_t i=0;i<vertices.size();i+=4){
  const auto normal=vertices[i].flags&7u,material=(vertices[i].flags>>3u)&255u; if(material==14||material==15)continue;
  const int axis=normal<2?0:normal<4?1:2;std::array<double,3> low{1e9,1e9,1e9},high{-1e9,-1e9,-1e9};
  for(int j=0;j<4;++j){const auto v=vertices[i+j];const double p[]{v.x,v.y,v.z};for(int a=0;a<3;++a){low[a]=std::min(low[a],p[a]);high[a]=std::max(high[a],p[a]);}}
  std::array<int,3> begin,end;for(int a=0;a<3;++a)if(a==axis)begin[a]=end[a]=int(std::round(low[a]+(normal%2?.5:-.5)));else{begin[a]=int(std::round(low[a]+.5));end[a]=int(std::round(high[a]-.5));}
  for(int z=begin[2];z<=end[2];++z)for(int y=begin[1];y<=end[1];++y)for(int x=begin[0];x<=end[0];++x)assert(faces.emplace(x,y,z,normal,material).second);
 }
}
int run(){
 TerrainRegionSet source(TerrainSettings{1337,0,0});assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 for(int z=0;z<16;++z)for(int x=0;x<16;++x)for(int y=1;y<=x/2;++y)assert(setBlock(source.active,x,y,z,BlockType::Stone));
 assert(setBlock(source.active,8,2,8,BlockType::Air));auto mesh=buildExactColumnMesh(source.settings,0,0,&source);assert(mesh.ready&&mesh.exactVoxels&&mesh.volumetric&&mesh.step==1);
 std::set<Face> actual,expected;expand(actual,mesh.vertices);TerrainVisualCache cache;
 for(int y=-16;y<=16;++y){auto reference=buildTerrainVisualMesh(source,{0,y,0},&cache);assert(reference.status==SurfaceStatus::Ready);std::vector<HorizonVertex> vertices;
  for(const auto& v:reference.vertices){vertices.push_back({v.x,v.y+y*16,v.z,v.u,v.v,unsigned(v.normal)|(unsigned(v.material)<<3)});}
  expand(expected,vertices);
 }
 assert(actual==expected&&mesh.vertices.size()<expected.size()*4);
 for(auto index:mesh.indices)assert(index<mesh.vertices.size());
 for(int y=1;y<32;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x)assert(setBlock(source.active,x,y,z,(x+y+z)%2?BlockType::Stone:BlockType::Air));
 mesh=buildExactColumnMesh(source.settings,0,0,&source);assert(mesh.ready&&mesh.vertices.size()>65535&&*std::max_element(mesh.indices.begin(),mesh.indices.end())>65535);
 assert(!buildExactColumnMesh(source.settings,INT32_MAX,0,&source).ready);
 HorizonCache horizon;horizon.exactVoxels=true;assert(requestHorizon(horizon,source.settings,0,0,32));assert(horizon.volumeMode&&horizon.queue.size()==65*65);
 for(const auto& request:horizon.queue)assert(request.step==1);
 horizon.wantVolume=false;const auto revision=horizon.revision;assert(requestHorizon(horizon,source.settings,0,0,32)&&horizon.revision==revision);
 Environment e;e.effectsEnabled=true;auto fog=horizonFogBands(e,true,false,32,512,true);assert(fog.atmosphere[0]==496&&fog.atmosphere[1]==512&&fog.readiness[0]==496);
 assert(horizonFogLimit(32,32,7.5,7.5,30,true)==512);
 HorizonCache complete;complete.exactVoxels=true;assert(requestHorizon(complete,source.settings,0,0,12));
 for(const auto& request:complete.queue){HorizonMesh owner;owner.ready=true;owner.exactVoxels=true;owner.volumetric=true;owner.chunkX=request.key[0];owner.chunkZ=request.key[1];owner.step=1;complete.tiles.emplace(request.key,HorizonTile{owner,1,complete.revision});}
 const auto coverage=inspectHorizonCoverage(complete,[&](HorizonKey){return std::optional<HorizonUploadStamp>{{1,1,true,true}};});assert(coverage.presented==12&&coverage.fallback==12);

 return 0;
}const bool registered=test_harness::add("exact_column_greedy_faces_equal_native_voxels_and_support_large_indices",run);
}
