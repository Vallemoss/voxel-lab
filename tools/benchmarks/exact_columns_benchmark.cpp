// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "render/horizon/HorizonWorker.hpp"
#include <chrono>
#include <bit>
#include <thread>
#include <iostream>
#include <map>
#include <stdexcept>
namespace {
using Clock=std::chrono::steady_clock;
std::uint64_t digest(const HorizonMesh& mesh){
 std::uint64_t h=1469598103934665603ull;const auto mix=[&](std::uint32_t n){h=(h^n)*1099511628211ull;};
 for(const auto& p:mesh.vertices){for(float f:{p.x,p.y,p.z,p.u,p.v})mix(std::bit_cast<std::uint32_t>(f));mix(p.flags);}
 for(auto index:mesh.indices)mix(index);
 return h;
}
}
int main(){
 const auto settings=terrainPreset(TerrainProfile::Geology,1337);
 std::map<HorizonKey,std::uint64_t> reference;
 std::cout<<"workers,slots,columns,wall_ms,worker_ms,vertices,indices,payload24_bytes,payload12_bytes,matching_geometry\n";
 for(int workers:{1,2,2,1,1,2}){
  const auto start=Clock::now();HorizonWorker pool(workers,workers==1?2:8);int submitted=0,completed=0;
  std::size_t vertices=0,indices=0;double workerMs=0;
  while(completed<64){
   while(submitted<64&&pool.outstanding()<pool.capacity()){
    const HorizonKey key{submitted%8-4,submitted/8-4};
    if(!pool.submit({key,1,true,1,settings,{},0,nullptr,true}))throw std::runtime_error("Submission failed");
    ++submitted;
   }
   if(auto result=pool.poll()){
    if(!result->mesh.ready)throw std::runtime_error("Build failed");
    const auto hash=digest(result->mesh);auto found=reference.find(result->key);
    if(found==reference.end())reference[result->key]=hash;else if(found->second!=hash)throw std::runtime_error("Geometry changed with worker count");
    vertices+=result->mesh.vertices.size();indices+=result->mesh.indices.size();workerMs+=result->buildMilliseconds;++completed;
   }else std::this_thread::sleep_for(std::chrono::microseconds(100));
  }
  const double wall=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
  std::cout<<workers<<','<<pool.capacity()<<",64,"<<wall<<','<<workerMs<<','<<vertices<<','<<indices<<','<<vertices*24+indices*4<<','<<vertices*12+indices*4<<",1"<<std::endl;
 }
}
