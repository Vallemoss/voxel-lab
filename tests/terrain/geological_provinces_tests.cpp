// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/GeologyFields.hpp"
#include "terrain/Terrain.hpp"
#include "diagnostics/Benchmark.hpp"
#include "persistence/Save.hpp"
#include "terrain/TerrainChunk.hpp"
#include <cassert>
#include <set>
#include <array>
#include <algorithm>
namespace voxel_tests::geological_provinces {
int run(){
 static_assert(unsigned(TerrainProfile::Natural)==11&&unsigned(TerrainProfile::Meadow)==12&&unsigned(TerrainProfile::Crags)==13&&unsigned(TerrainProfile::Geology)==14);
 const char* basin[]{"voxel","--world","geology-v9"};
 assert(parseBenchmarkArguments(3,basin).world==TerrainProfile::GeologyV9);
 const char* springs[]{"voxel","--world","geology-v5"};
 assert(parseBenchmarkArguments(3,springs).world==TerrainProfile::GeologyV5);
 const char* coastal[]{"voxel","--world","geology-v4"};
 assert(parseBenchmarkArguments(3,coastal).world==TerrainProfile::GeologyV4);
 auto s=terrainPreset(TerrainProfile::Geology,1337);assert(validTerrainSettings(s));
 const char* args[]{"voxel","--world","geology"};auto cmd=parseBenchmarkArguments(3,args);assert(cmd.valid&&cmd.world==TerrainProfile::Geology);
 const char* natural[]{"voxel","--world","natural"};assert(parseBenchmarkArguments(3,natural).world==TerrainProfile::Natural);
 for(unsigned id=1;id<=22;++id){WorldSave save{terrainPreset(static_cast<TerrainProfile>(id),42),{}};auto bytes=encodeWorldSave(save);WorldSave restored;assert(bytes.size()==28&&bytes[4]==1&&bytes[8]==id&&decodeWorldSave(bytes,restored));assert(encodeWorldSave(restored)==bytes);}
 WorldSave save{s,{}};auto bytes=encodeWorldSave(save);WorldSave unchanged{terrainPreset(TerrainProfile::Classic,1),{}};
 bytes[8]=23;assert(!decodeWorldSave(bytes,unchanged)&&unchanged.settings.profile==TerrainProfile::Classic);
 bytes[8]=14;bytes[4]=2;assert(!decodeWorldSave(bytes,unchanged));
 // Whole-range, chunk-column and per-cell readers agree for all versioned profiles.
 for(unsigned id=1;id<=22;++id){auto settings=terrainPreset(static_cast<TerrainProfile>(id),42);
  for(int z:{-2049,-257,-1,0,255,2048,100000001})for(int x:{-2049,-257,-1,0,255,2048,-100000001}){
   std::array<BlockType,513> range;assert(sampleTerrainRange(settings,x,z,-256,range));int h;assert(sampleTerrainHeight(settings,x,z,h));
   for(int y:{-256,-239,-17,0,31,128,256}){TerrainColumn column;int base=splitBlockPosition({x,y,z}).chunk.y*16;assert(sampleTerrainColumn(settings,{x,base,z},column));BlockType cell;assert(sampleTerrainBlock(settings,{x,y,z},cell));assert(range[y+256]==cell&&column[y-base]==cell&&cell==terrainLayer(settings,{x,y,z},h));}
  }
 }

 assert(validTerrainSettings({1337,-200,200,TerrainProfile::GeologyV3}));
 assert(!validTerrainSettings({1337,-200,200,static_cast<TerrainProfile>(23)}));
 for(auto seed:{1337u,42u,2026u}){
  std::set<int> provinces;int low=200,high=-200;
  for(int z=-4096;z<=4096;z+=67)for(int x=-4096;x<=4096;x+=71){auto f=sampleGeologyFields(seed,x,z);int h;auto settings=terrainPreset(TerrainProfile::Geology,seed);assert(sampleTerrainHeight(settings,x,z,h)&&h==f.height);provinces.insert(f.province);low=std::min(low,h);high=std::max(high,h);}
  assert(provinces.size()==3&&high-low>45);
  for(int bz:{-2048,-1,0,1,2048})for(int bx:{-2048,-1,0,1,2048})for(int z=0;z<8;++z)for(int x=0;x<8;++x){
   auto node=watershedNode(seed,bx*8+x,bz*8+z);int steps=0;
   while(!node.terminal){auto parent=watershedNode(seed,node.parentX,node.parentZ);assert(parent.rank==node.rank-1&&parent.waterY<node.waterY);assert(++steps<15);node=parent;}
   assert(node.rank==0);
  }
  // No catchment seam: immediate boundary neighbors remain ordinary coherent relief.
  for(int axis:{-4096,-2048,0,2048,4096})for(int p=-4096;p<=4096;p+=43){
   assert(std::abs(sampleGeologyFields(seed,axis-1,p).height-sampleGeologyFields(seed,axis,p).height)<=3);
   assert(std::abs(sampleGeologyFields(seed,p,axis-1).height-sampleGeologyFields(seed,p,axis).height)<=3);
  }
  for(int z:{INT32_MIN,-257,-256,-1,0,255,256,INT32_MAX})for(int x:{INT32_MIN,-257,-256,-1,0,255,256,INT32_MAX}){auto a=sampleGeologyFields(seed,x,z),b=sampleGeologyFields(seed,x,z);assert(a.height==b.height&&a.riverDistance==b.riverDistance);}
 }
 return 0;
}
const bool registered=test_harness::add("geological_provinces",run);
}
