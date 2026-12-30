// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "render/lighting/SkyColumn.hpp"
#include "TestHarness.hpp"
#include "render/streaming/RoofWorker.hpp"
#include <cassert>
#include <chrono>
#include <thread>
#include <climits>
namespace voxel_tests::bounded_roof_worker {
int run(){
 auto snapshot=std::make_shared<TerrainRegionSet>();assert(ensureRegion(snapshot->active,{0,0,0}));assert(setBlock(snapshot->active,0,9,0,BlockType::Stone));
 assert(skyExposure(INT_MAX,7)==SkyExposure::Unknown);
 for(int x:{15,16})for(int z:{15,16}){
  for(auto type:{BlockType::Stone,BlockType::Air,BlockType::Stone}){
   assert(setBlock(snapshot->active,x,3,z,BlockType::Stone));
   assert(setBlock(snapshot->active,x,11,z,type));
   const int roof=sampleSkyRoofColumn(snapshot->active,nullptr,x,z);
   assert(roof==(type==BlockType::Air?3:11));
   assert(skyExposure(roof,10)==(type==BlockType::Air?SkyExposure::Direct:SkyExposure::Covered));
  }
 }
 RoofWorker worker;worker.cancel(7);RoofRequest request;request.snapshot=snapshot;request.revision=7;request.reset=true;
 assert(worker.submit(request));assert(!worker.submit(request));assert(worker.outstanding()==1);worker.cancel(8);
 std::optional<RoofResult> result;
 for(int i=0;i<2000&&!result;++i){result=worker.poll();if(!result)std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(result&&result->revision==7&&!result->failed);assert(worker.outstanding()==0&&worker.remaining()==0);
 request.revision=8;request.edits={{0,0}};assert(worker.submit(request));result.reset();
 for(int i=0;i<2000&&!result;++i){result=worker.poll();if(!result)std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(result&&!result->cancelled&&!result->failed&&result->heights.size()==RoofWorkerSide*RoofWorkerSide);
 for(int z=0;z<RoofWorkerSide;++z)for(int x=0;x<RoofWorkerSide;++x)assert(result->heights[x+RoofWorkerSide*z]==sampleSkyRoofColumn(snapshot->active,nullptr,x-RoofWorkerSide/2,z-RoofWorkerSide/2));
 assert(result->cacheColumns<=RoofWorkerSide*RoofWorkerSide);
 auto procedural=std::make_shared<TerrainRegionSet>(terrainPreset(TerrainProfile::GeologyV2,1337));
 request.snapshot=procedural;request.procedural=true;request.solveSection=true;request.reset=true;
 request.anchor={0,16,0};result.reset();assert(worker.submit(request));
 for(int i=0;i<10000&&!result;++i){result=worker.poll();if(!result)std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(result&&result->section&&!result->failed);
 assert((result->section->key==ChunkKey{0,1,0}));
 for(int y=16;y<32;++y){
  BlockType type;
  assert(sampleTerrainBlock(procedural->settings,{0,y,0},type));
  const unsigned sky=result->section->at((y-16)*16);
  assert((sky==16)==isOpaqueFullCube(type));
  if(y>result->heights[(RoofWorkerSide*RoofWorkerSide)/2])assert(sky==15);
 }
 request.anchor={INT_MIN+RoofWorkerSide/2-1,0,0};assert(!worker.submit(request));request.anchor={INT_MAX-RoofWorkerSide/2+1,0,0};assert(!worker.submit(request));
 request.anchor={INT_MIN+128,0,INT_MAX-128};assert(worker.submit(request));worker.cancel(9); // Signed valid margins and shutdown with outstanding work.
 return 0;
}
const bool registered=test_harness::add("bounded_roof_worker",run);
}
