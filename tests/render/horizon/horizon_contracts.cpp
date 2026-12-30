// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::distant_geometry {
int run(){
 auto s=terrainPreset(TerrainProfile::Reaches,1337);
 for(int step:{1,2,4})for(int x:{-3,0,17}){
  auto m=buildHorizonMesh(s,x,-2,step);assert(m.ready && m.indices.size()%6==0&&m.vertices.size()<65536&&validBounds(m.bounds));
  for(auto i:m.indices)assert(i<m.vertices.size());
  for(auto v:m.vertices){assert(containsPoint(m.bounds,{v.x,v.y,v.z}));assert((v.flags>>3)<4);assert((v.flags&7)<6);}
  for(std::size_t i=0;i<m.indices.size();i+=3){
   auto a=m.vertices[m.indices[i]],b=m.vertices[m.indices[i+1]],c=m.vertices[m.indices[i+2]];
   const float nx=(b.y-a.y)*(c.z-a.z)-(b.z-a.z)*(c.y-a.y),ny=(b.z-a.z)*(c.x-a.x)-(b.x-a.x)*(c.z-a.z),nz=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
   int d=a.flags&7;assert((d==0?nx:d==1?-nx:d==2?ny:d==4?nz:-nz)>0);
  }
 }
 assert(!buildHorizonMesh(s,0,0,3).ready && !buildHorizonMesh(s,std::numeric_limits<int>::max(),0,4).ready);
 for(int x=-80;x<80;x+=7){HorizonColumn c;assert(sampleHorizonColumn(s,x,-11,c));BlockType t;assert(sampleTerrainBlock(s,{x,c.height,-11},t)&&t==c.type&&t!=BlockType::Air);}
return 0;
}
const bool registered=test_harness::add("distant_geometry",run);
}

#include "render/horizon/HorizonCache.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::horizon_requests {
int run(){
 HorizonCache c;TerrainSettings flat{1337,0,0};
 assert(!requestHorizon(c,flat,0,0,11));assert(!requestHorizon(c,flat,std::numeric_limits<int>::max(),0,12));
 assert(requestHorizon(c,flat,-1,-1,12));assert(c.queue.size()==625&&c.coverage==-1);
 assert(advanceHorizon(c,1)==HorizonProgress::Pending&&c.tiles.size()==1&&c.coverage==0);
 auto cursor=c.cursor;assert(requestHorizon(c,flat,-1,-1,12)&&c.cursor==cursor);
 while(advanceHorizon(c,64)==HorizonProgress::Pending){}
 assert(c.tiles.size()==625&&c.coverage==12&&horizonPayloadBytes(c)>0);
 assert(requestHorizon(c,flat,0,-1,12)&&c.tiles.size()<625);
 while(advanceHorizon(c,64)==HorizonProgress::Pending){}
 assert(c.tiles.size()==625&&c.coverage==12);
 assert(requestHorizon(c,flat,0,-1,32)&&c.queue.size()<=4225);
 assert(requestHorizon(c,flat,100,100,12)&&c.tiles.empty());
 assert(advanceHorizon(c,0)==HorizonProgress::Failed);
 auto changed=flat;changed.seed=9;assert(requestHorizon(c,changed,100,100,12)&&c.tiles.empty());
return 0;
}
const bool registered=test_harness::add("horizon_requests",run);
}

#include "render/horizon/HorizonFog.hpp"
#include <cassert>
namespace voxel_tests::horizon_fog {
int run(){
 assert(horizonFogLimit(12,12,0,0,30)==160);
 assert(horizonFogLimit(32,32,0,0,30)==480);
 assert(horizonFogLimit(12,0,0,0,30)==28);
 assert(horizonFogLimit(12,-1,0,0,0.1)==0.25f);
 const float next=approachHorizonFog(30,160,0.016);
 assert(next>30&&next<160);
 assert(approachHorizonFog(160,20,0.016)==20);
 assert(approachHorizonFog(30,160,0)==30);
 for(int radius:{12,20,32})for(int coverage=0;coverage<=radius;++coverage)
 for(double x:{-0.49,0.0,7.0,15.49}){auto end=horizonFogLimit(radius,coverage,x,x,20);assert(end>0&&end<=(radius-2)*16);}
return 0;
}
const bool registered=test_harness::add("horizon_fog",run);
}

#include "render/horizon/HorizonCache.hpp"
#include "terrain/TerrainRegions.hpp"
#include "diagnostics/StatsPanel.hpp"
#include <cassert>
namespace voxel_tests::edited_horizon {
int run(){
 assert(nextViewDistance(12)==16&&nextViewDistance(32)==12&&nextViewDistance(12,true)==32&&nextViewDistance(32,true)==28);
 TerrainSettings s{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet regions(s);
 assert(activateTerrainRegion(regions,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(regions.active,2,5,2,BlockType::Stone));
 HorizonColumn c;assert(sampleHorizonColumn(s,2,2,c,&regions)&&c.height==5&&c.type==BlockType::Stone);
 regions.active.changes.chunks.clear();
 assert(deactivateTerrainRegion(regions,{0,0,0})==TerrainRegionStatus::Deactivated);
 assert(sampleHorizonColumn(s,2,2,c,&regions)&&c.height==5);
 HorizonCache cache;cache.source=&regions;assert(requestHorizon(cache,s,0,0,12));
 assert(advanceHorizon(cache,1)==HorizonProgress::Pending);
 auto serial=cache.tiles.at({0,0}).serial;invalidateHorizon(cache,{2,5,2});
 assert(requestHorizon(cache,s,0,0,12));assert(advanceHorizon(cache,1)==HorizonProgress::Pending);
 assert(cache.tiles.at({0,0}).serial>serial);
 FrameStatistics stats{60,1,0.02,{}};auto before=makeStatsPanel(stats,{});
 stats.lastFrame.viewDistanceChunks=32;stats.lastFrame.horizonCoverageChunks=30;stats.lastFrame.horizonPending=12;
 assert(makeStatsPanel(stats,{}).pixels!=before.pixels);
return 0;
}
const bool registered=test_harness::add("edited_horizon",run);
}

#include "render/horizon/HorizonCache.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::horizon_budget {
int run(){
 HorizonCache c;TerrainSettings flat{1337,0,0};
 assert(requestHorizon(c,flat,-10,5,32));assert(c.queue.size()==4225);
 assert(advanceHorizon(c,4,-1)==HorizonProgress::Failed);
 assert(advanceHorizon(c,4,std::numeric_limits<double>::quiet_NaN())==HorizonProgress::Failed);
 int steps=0;
 while(c.cursor<c.queue.size()){auto before=c.serial;assert(advanceHorizon(c,64,2)!=HorizonProgress::Failed);assert(c.serial>before&&c.serial-before<=64);assert(c.tiles.size()<=4225);assert(++steps<5000);}
 assert(c.coverage==32&&c.tiles.size()==4225);
 for(int x:{-9,-8,-20,-10}){assert(requestHorizon(c,flat,x,5,12));for(int i=0;i<3;++i)assert(advanceHorizon(c,4)!=HorizonProgress::Failed);assert(c.tiles.size()<=625);}
return 0;
}
const bool registered=test_harness::add("horizon_budget",run);
}

#include "terrain/GeologySoil.hpp"
namespace voxel_tests::edited_geological_wall {
int run(){
 HorizonColumn legacy;assert(sampleHorizonColumn(TerrainSettings{1337,0,0},0,0,legacy)&&legacy.soilDepth==4);
 TerrainSettings settings{1337,0,0,TerrainProfile::Geology};TerrainRegionSet regions(settings);
 assert(activateTerrainRegion(regions,{0,6,0})==TerrainRegionStatus::Generated);
 for(auto type:{BlockType::Grass,BlockType::Dirt}){
  assert(setBlock(regions.active,2,200,2,type));
  HorizonColumn column;assert(sampleHorizonColumn(settings,2,2,column,&regions));
  assert(column.height==200&&column.type==type&&column.soilDepth==0);
  auto mesh=buildHorizonMesh(settings,0,0,1,&regions);assert(mesh.ready);
  unsigned stone=0,loose=0;
  for(std::size_t i=0;i<mesh.vertices.size();i+=4){
   const auto& v=mesh.vertices[i];if((v.flags&7)==2)continue;
   float low=v.y,high=v.y;for(unsigned j=1;j<4;++j){low=std::min(low,mesh.vertices[i+j].y);high=std::max(high,mesh.vertices[i+j].y);}
   if(high<100)continue;
   if((v.flags>>3)==3){assert(high==199.5f);++stone;}
   else {assert(low==199.5f&&high==200.5f);++loose;}
  }
  assert(stone==4&&loose==4);
 }
 return 0;
}
const bool registered=test_harness::add("edited_geological_wall",run);
}
