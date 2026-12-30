// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/GeologyHabitat.hpp"
#include "render/vegetation/SurfaceFeatures.hpp"
#include "render/SceneSpace.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
namespace {int run(){
 std::array<unsigned,5> kinds{};unsigned samples=0,accepted=0,changed=0;
 for(auto seed:{1337u,42u,2026u}){
  for(int z=-4096;z<=4096;z+=43)for(int x=-4096;x<=4096;x+=47){
   auto f=sampleGeologyFields(seed,x,z,true);auto hash=std::uint32_t(x)*73856093u^std::uint32_t(z)*19349663u^seed;
   auto kind=geologyPlantKind(seed,x,z,f.height,hash,true);assert(kind==geologyPlantKind(seed,x,z,f.height,hash,true));
   ++samples;if(kind>=0){++accepted;++kinds[kind];assert(geologyWaterHeight(f,f.height)==f.height&&f.riverDistance>=11&&f.highlandWeight<=240);}
   changed+=kind!=geologyPlantKind(seed+1,x,z,f.height,hash,true);
  }
  TerrainRegionSet source(terrainPreset(TerrainProfile::GeologyV2,seed));PlantPlacementCache cache;
  for(int x:{-128,0,128}){int h;assert(sampleTerrainHeight(source.settings,x,0,h));std::array<double,3> eye{double(x),double(h+3),0};
   auto actual=gatherSurfacePlants(source,eye,32,&cache);assert(actual==gatherSurfacePlants(source,eye,32));
   auto misses=cache.misses;assert(actual==gatherSurfacePlants(source,eye,32,&cache)&&cache.misses==misses);
   for(auto& group:actual)for(auto plant:group){auto p=renderToWorldPoint({plant.x,plant.y,plant.z});int px=int(std::floor(p[0]+.5)),py=int(std::floor(p[1]-.5)),pz=int(std::floor(p[2]+.5));int y;assert(sampleTerrainHeight(source.settings,px,pz,y));assert(py==y&&readTerrainVisualCell(source,{px,py,pz},y)==BlockType::Grass);}
  }
 }
 assert(accepted>100&&accepted<samples/3&&changed>100);for(auto n:kinds)assert(n>0);
 std::cout<<"Refined habitat candidates "<<accepted<<'/'<<samples<<"; kinds";for(auto n:kinds)std::cout<<' '<<n;std::cout<<'\n';return 0;
}const bool registered=test_harness::add("refined_biome_clusters_and_cached_support",run);}
