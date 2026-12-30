// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/GeologyHabitat.hpp"
#include "render/vegetation/SurfaceFeatures.hpp"
#include "render/water/FluidSurface.hpp"
#include "render/SceneSpace.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
namespace voxel_tests::geological_features {
std::uint32_t mix(std::uint32_t value){value^=value>>16;value*=0x7feb352du;value^=value>>15;value*=0x846ca68bu;return value^(value>>16);}
int run(){
 unsigned tested=0,accepted=0,different=0,plants=0;std::array<unsigned,5> habitats{};
 for(auto seed:{1337u,42u,2026u}){
  for(int z=-4096;z<=4096;z+=43)for(int x=-4096;x<=4096;x+=47){
   auto f=sampleGeologyFields(seed,x,z);auto hash=mix(seed^std::uint32_t(x)*0x9e3779b9u^std::uint32_t(z)*0x85ebca6bu);
   int kind=geologyPlantKind(seed,x,z,f.height,hash);assert(kind==geologyPlantKind(seed,x,z,f.height,hash));
   ++tested;if(kind>=0){++accepted;++habitats[kind];assert(f.riverDistance>=11&&f.highlandWeight<=224&&geologyWaterHeight(f,f.height)==f.height);}
   if(f.drainageCandidate&&f.height<f.waterY)assert(kind==-1);
   different+=kind!=geologyPlantKind(seed+1,x,z,f.height,hash);
  }
  auto settings=terrainPreset(TerrainProfile::Geology,seed);TerrainRegionSet source(settings);PlantPlacementCache cache;
  bool edited=false;
  for(int z:{-1024,0,1024})for(int x:{-2048,-1024,0,1024}){
   int height;assert(sampleTerrainHeight(settings,x,z,height));std::array<double,3> eye{double(x),double(height+2),double(z)};
   auto expected=gatherSurfacePlants(source,eye,32),actual=gatherSurfacePlants(source,eye,32,&cache);assert(actual==expected);
   auto misses=cache.misses;assert(gatherSurfacePlants(source,eye,32,&cache)==expected&&cache.misses==misses);
   for(unsigned kind=0;kind<5;++kind)for(auto plant:actual[kind]){
    ++plants;auto point=renderToWorldPoint({plant.x,plant.y,plant.z});int px=int(std::floor(point[0]+.5)),pz=int(std::floor(point[2]+.5)),h;assert(sampleTerrainHeight(settings,px,pz,h));
    int tx=int(std::floor(px/4.0)),tz=int(std::floor(pz/4.0));auto hash=mix(seed^std::uint32_t(tx)*0x9e3779b9u^std::uint32_t(tz)*0x85ebca6bu);
    assert(geologyPlantKind(seed,px,pz,h,hash)==int(kind));
    assert(readTerrainVisualCell(source,{px,h,pz},h)==BlockType::Grass&&readTerrainVisualCell(source,{px,h+1,pz},h)==BlockType::Air);
   }
   if(!edited){
    for(auto& kind:actual)if(!kind.empty()){
     auto point=renderToWorldPoint({kind.front().x,kind.front().y,kind.front().z});GridPosition support{int(std::floor(point[0]+.5)),int(std::floor(point[1]-.5)),int(std::floor(point[2]+.5))};auto region=splitChunkPosition(splitBlockPosition(support).chunk).region;
     assert(activateTerrainRegion(source,region)==TerrainRegionStatus::Generated);
     assert(gatherSurfacePlants(source,eye,32)==expected);
     assert(setBlock(source.active,support.x,support.y,support.z,BlockType::Stone));invalidatePlantPlacement(cache,support);
     auto changed=gatherSurfacePlants(source,eye,32);assert(changed!=expected&&gatherSurfacePlants(source,eye,32,&cache)==changed);
     source.active.changes.chunks.clear();assert(deactivateTerrainRegion(source,region)==TerrainRegionStatus::Deactivated);
     assert(gatherSurfacePlants(source,eye,32)==changed&&gatherSurfacePlants(source,eye,32,&cache)==changed);
     edited=true;break;
    }
   }
  }
  assert(edited);
 }
 assert(accepted>100&&accepted<tested/3&&different>100&&plants>30);for(auto n:habitats)assert(n>0);
 std::cout<<accepted<<" / "<<tested<<" sparse habitat candidates; "<<plants<<" supported cached/uncached plants verified\n";
 return 0;
}
const bool registered=test_harness::add("geological_features",run);
}
namespace voxel_tests::geological_fluid_geometry {
int run(){
 unsigned tops=0;
 for(auto seed:{1337u,42u,2026u}){
  auto settings=terrainPreset(TerrainProfile::Geology,seed);TerrainRegionSet source(settings);
  auto node=watershedNode(seed,0,0);while(!node.terminal)node=watershedNode(seed,node.parentX,node.parentZ);
  auto key=splitBlockPosition({int(node.x),node.waterY,int(node.z)}).chunk;
  TerrainVisualCache cache;
  for(int offset:{0,1}){
   auto chunk=key;chunk.x+=offset;auto mesh=buildFluidSurface(source,chunk,&cache);assert(mesh.ready&&mesh.waterIndices>0);
   for(std::size_t i=0;i<mesh.vertices.size();i+=4){const auto& v=mesh.vertices[i];if((v.flags&7)!=2)continue;
    int x=chunk.x*16+int(std::lround(v.x+.5f)),y=chunk.y*16+int(std::lround(v.y-.5f)),z=chunk.z*16+int(std::lround(v.z-.5f));
    auto f=sampleGeologyFields(seed,x,z);assert(y==f.waterY&&f.height<y);BlockType cell,above;assert(sampleTerrainBlock(settings,{x,y,z},cell)&&cell==BlockType::Water);assert(sampleTerrainBlock(settings,{x,y+1,z},above)&&above==BlockType::Air);++tops;
   }
  }
  // A cell pair straddling the chunk edge has the same standing basin datum.
  int boundary=(key.x+1)*16;for(int x:{boundary-1,boundary}){BlockType type;assert(sampleTerrainBlock(settings,{x,node.waterY,int(node.z)},type)&&type==BlockType::Water);}
  HorizonColumn column;assert(sampleHorizonColumn(settings,int(node.x),int(node.z),column)&&column.type==BlockType::Water&&column.height==node.waterY);
 }
 assert(tops>500);return 0;
}
const bool registered=test_harness::add("geological_fluid_geometry",run);
}
