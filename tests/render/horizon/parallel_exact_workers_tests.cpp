// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/horizon/HorizonWorker.hpp"
#include <cassert>
#include <chrono>
#include <thread>
namespace {int run(){
 for(auto count:{1,2,3}){
 HorizonWorker workers(count,8);TerrainSettings settings{1337,0,0};assert(workers.capacity()==8);
 for(int i=0;i<8;++i)assert(workers.submit({{i,0},1,true,1,settings,{},0,nullptr,true}));
 assert(!workers.submit({{8,0},1,true,1,settings,{},0,nullptr,true}));
 std::set<HorizonKey> complete;
 for(int i=0;i<20000&&workers.outstanding();++i){
  if(auto result=workers.poll()){
   assert(result->mesh.ready&&result->mesh.exactVoxels&&complete.insert(result->key).second);
   auto oracle=buildExactColumnMesh(settings,result->key[0],result->key[1]);
   assert(result->mesh.indices==oracle.indices&&result->mesh.vertices.size()==oracle.vertices.size());
   for(std::size_t n=0;n<oracle.vertices.size();++n){const auto a=oracle.vertices[n],b=result->mesh.vertices[n];assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.u==b.u&&a.v==b.v&&a.flags==b.flags);}
  }else std::this_thread::sleep_for(std::chrono::milliseconds(1));
 }
 assert(complete.size()==8&&workers.outstanding()==0&&workers.pendingKeys().empty());
 }
 return 0;
}const bool registered=test_harness::add("exact_worker_pools_bound_eight_slots_and_match_serial_geometry",run);}
