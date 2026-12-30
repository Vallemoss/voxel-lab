// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/GeologyFields.hpp"
#include "terrain/GeologySoil.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include <cassert>
#include <array>
#include <iostream>
namespace voxel_tests::geological_soil {
int run(){
 for(auto seed:{1337u,42u,2026u}){
  auto settings=terrainPreset(TerrainProfile::Geology,seed);std::array<unsigned,3> count{},grass{},stone{};std::array<unsigned,8> depths{};
  for(int z=-4096;z<=4096;z+=79)for(int x=-4096;x<=4096;x+=83){auto f=sampleGeologyFields(seed,x,z);auto soil=sampleGeologySoil(settings,x,z,f.height);unsigned band=f.highlandWeight<64?0:f.highlandWeight<192?1:2;++count[band];grass[band]+=soil.surface==BlockType::Grass;stone[band]+=soil.surface==BlockType::Stone;++depths[soil.depth];
   assert(terrainLayer(settings,{x,f.height,z},f.height)==soil.surface);
   for(int depth=1;depth<=8;++depth){auto type=terrainLayer(settings,{x,f.height-depth,z},f.height);assert(type!=BlockType::Grass);assert(type==BlockType::Air||type==BlockType::Stone||type==BlockType::Dirt||type==BlockType::Sand||type==BlockType::Gravel);}
   // Distant top and vertical loose-layer metadata use exactly the same context.
   if((x+4096)%415==0&&(z+4096)%395==0){HorizonColumn horizon;assert(sampleHorizonColumn(settings,x,z,horizon));assert(horizon.height==soil.waterHeight&&horizon.type==(soil.waterHeight>f.height?BlockType::Water:soil.surface)&&(horizon.type==BlockType::Water||horizon.soilDepth==soil.depth));}
  }
  for(int band=0;band<3;++band){assert(count[band]>100&&grass[band]*100>count[band]*55&&stone[band]*100<count[band]*40);std::cout<<"soil "<<seed<<" band "<<band<<": "<<grass[band]<<" grass, "<<stone[band]<<" stone / "<<count[band]<<'\n';}
  unsigned kinds=0;for(auto n:depths)kinds+=n>0;assert(kinds>=5&&depths[0]>0);
 }
 return 0;
}
const bool registered=test_harness::add("geological_soil",run);
}
