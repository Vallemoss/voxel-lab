// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonWorker.hpp"
#include <cassert>
#include <thread>
#include <chrono>
namespace voxel_tests::bounded_horizon_worker {
int run(){
 TerrainRegionSet live(TerrainSettings{1337,0,0,TerrainProfile::Reaches});
 assert(activateTerrainRegion(live,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(live.active,1,1,1,BlockType::OakPlanks));
 assert(!snapshotHorizonSource(live,{1000,-1000},false));
 auto empty=snapshotHorizonSource(live,{1000,-1000});assert(empty&&empty->settings.seed==live.settings.seed);
 auto snapshot=snapshotHorizonSource(live,{0,0},false);assert(snapshot);

 assert(setBlock(live.active,1,1,1,BlockType::Air));
 assert(queryBlock(snapshot->active,1,1,1).type==BlockType::OakPlanks);
 auto expected=buildHorizonMesh(live.settings,0,0,1,snapshot.get());HorizonWorker worker;
 assert(!worker.submit({{0,0},3,false,41,live.settings,snapshot}));
 assert(worker.submit({{0,0},1,false,42,live.settings,snapshot}));
 assert(worker.submit({{0,0},4,true,43,live.settings,snapshot}));
 assert(!worker.submit({{0,0},1,false,44,live.settings,snapshot}));
 int results=0;
 for(int wait=0;wait<10000&&results<2;++wait){
  if(auto result=worker.poll()){
   assert(result->mesh.ready);
   if(result->revision==42){
    assert(result->mesh.indices==expected.indices&&result->mesh.vertices.size()==expected.vertices.size());
    for(std::size_t i=0;i<expected.vertices.size();++i){auto a=expected.vertices[i],b=result->mesh.vertices[i];assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.flags==b.flags);}
   }else{
    assert(result->revision==43&&result->mesh.volumetric);
    auto cave=buildCaveHorizonMesh(live.settings,0,0,snapshot.get());
    assert(result->mesh.indices==cave.indices&&result->mesh.vertices.size()==cave.vertices.size());
    for(std::size_t i=0;i<cave.vertices.size();++i){auto a=cave.vertices[i],b=result->mesh.vertices[i];assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.flags==b.flags);}
   }
   ++results;
  }else std::this_thread::sleep_for(std::chrono::milliseconds(1));
 }
 assert(results==2&&worker.outstanding()==0);
 assert(worker.submit({{0,0},1,false,1,live.settings,snapshot}));assert(worker.submit({{1,0},1,false,1,live.settings,snapshot}));
 const auto cancelled=worker.discardBefore(100);assert(cancelled>=1&&cancelled<=2&&worker.outstanding()==2-cancelled);
 assert(worker.submit({{0,0},1,false,100,live.settings,snapshot}));bool newest=false;std::size_t polled=0;
 for(int i=0;i<10000&&worker.outstanding();++i){if(auto q=worker.poll()){++polled;newest|=q->revision==100;}else std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(newest&&worker.outstanding()==0&&polled+cancelled==3);
return 0;
}
const bool registered=test_harness::add("bounded_horizon_worker",run);
}
