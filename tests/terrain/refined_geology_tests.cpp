// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/GeologySoil.hpp"
#include "terrain/GeologyFields.hpp"
#include "terrain/TerrainChunk.hpp"
#include "diagnostics/Benchmark.hpp"
#include <cassert>
#include <iostream>
namespace {int run(){
 const char* args[]{"voxel","--world","geology-v2"};assert(parseBenchmarkArguments(3,args).world==TerrainProfile::GeologyV2);
 const char* latest[]{"voxel","--world","geology-v3"};
 assert(parseBenchmarkArguments(3,latest).world==TerrainProfile::GeologyV3);
 unsigned trunks=0,leaves=0,sites=0,grassy=0;
 auto modern=terrainPreset(TerrainProfile::GeologyV3,1337);
 for(int z=-40;z<40;++z)for(int x=-40;x<40;++x){
    int h=0;
    assert(sampleTerrainHeight(modern,x,z,h));
    TerrainColumn column;
    assert(sampleTerrainColumn(modern,{x,h,z},column));
    grassy+=column[0]==BlockType::Grass;
    sites+=sampleGeologySoil(modern,x,z,h).slope<=5;
    for(int i=1;i<16;++i){
        const auto b=column[i];
        if(b!=BlockType::OakLog && b!=BlockType::OakLeaves)continue;
        trunks+=b==BlockType::OakLog;
        leaves+=b==BlockType::OakLeaves;
        BlockType sample;
        assert(sampleTerrainBlock(modern,{x,h+i,z},sample)&&sample==b);
        if((b==BlockType::OakLog?trunks:leaves)==1){
            auto pos=splitBlockPosition({x,h+i,z});
            Chunk chunk;
            assert(sampleTerrainChunk(modern,pos.chunk,chunk)==TerrainChunkStatus::Ready);
            assert(getChunkBlock(chunk,(x%16+16)%16,((h+i)%16+16)%16,(z%16+16)%16)==b);
        }
    }
 }
 std::cout<<"suitable slope "<<sites<<" grass "<<grassy<<" V3 oak logs "<<trunks<<" leaves "<<leaves<<'\n';
 assert(sites>0 && grassy>0 && trunks>0 && leaves>trunks);
 unsigned different=0,grass=0,stone=0,wet=0;
 for(auto seed:{1337u,42u,2026u}){auto s=terrainPreset(TerrainProfile::GeologyV2,seed);
  for(int z=-2048;z<=2048;z+=61)for(int x=-2048;x<=2048;x+=67){
   auto f=sampleGeologyFields(s,x,z),legacy=sampleGeologyFields(seed,x,z);different+=f.height!=legacy.height;
   int h;assert(sampleTerrainHeight(s,x,z,h)&&h==f.height);auto soil=sampleGeologySoil(s,x,z,h);
   assert(soil.depth>=0&&soil.depth<=9);grass+=soil.surface==BlockType::Grass;stone+=soil.surface==BlockType::Stone;wet+=soil.waterHeight>h;
   BlockType cell;assert(sampleTerrainBlock(s,{x,h,z},cell));
   // Cave entrances may remove the upper envelope; surviving tops match soil.
   assert(cell==BlockType::Air||cell==soil.surface);
  }
  for(int edge:{-2048,0,2048})for(int z=-2048;z<=2048;z+=31){auto a=sampleGeologyFields(s,edge-1,z),b=sampleGeologyFields(s,edge,z);assert(std::abs(a.height-b.height)<=3);}
  for(int x:{-33,-1,0,31,2047}){std::array<BlockType,513> cells;assert(sampleTerrainRange(s,x,-17,-256,cells));for(int y=-256;y<=256;y+=17){BlockType cell;assert(sampleTerrainBlock(s,{x,y,-17},cell)&&cell==cells[y+256]);}}
 }
 assert(different>1000&&grass>1000&&stone>0&&wet>0);
 std::cout<<"Refined geology samples: grass "<<grass<<" stone "<<stone<<" wet "<<wet<<" changed heights "<<different<<'\n';return 0;
}const bool registered=test_harness::add("refined_geology_relief_soil_and_signed_seams",run);}
