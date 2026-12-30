// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/NativeWorker.hpp"
#include "render/horizon/HorizonWorker.hpp"
#include <cassert>
#include <thread>
#include <chrono>
namespace voxel_tests::native_worker {
int run(){
 TerrainRegionSet live(TerrainSettings{1337,0,0,TerrainProfile::Reaches});
 assert(activateTerrainRegion(live,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(live.active,1,1,1,BlockType::OakPlanks));auto snapshot=snapshotHorizonSource(live,{0,0});
 assert(setBlock(live.active,1,1,1,BlockType::Air));
 NativeWorker worker;assert(!worker.submit({{0,0},1,{}}));assert(worker.submit({{0,0},42,snapshot}));
 assert(!worker.submit({{1,0},43,snapshot}));bool ready=false;
 for(int i=0;i<10000&&!ready;++i){if(auto result=worker.poll()){
  assert(result->ready&&result->revision==42&&result->cache.chunks.size()==33);
  assert(getChunkBlock(result->cache.chunks.at({0,0,0}),1,1,1)==BlockType::OakPlanks);
  for(auto& [key,actual]:result->cache.chunks){Chunk expected;assert(readTerrainVisualChunk(*snapshot,{key[0],key[1],key[2]},expected));assert(actual.blocks==expected.blocks);}
  ready=true;
 }else std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(ready&&!worker.outstanding());
 NativeBuildRequest request{{0,0},43,snapshot};request.meshes=true;assert(worker.submit(std::move(request)));ready=false;
 for(int i=0;i<10000&&!ready;++i){if(auto result=worker.poll()){
  assert(result->ready&&result->slices.size()==33&&result->revision==43&&result->cache.chunks.size()<=5*33);
  for(int y=-16;y<=16;++y){auto expected=buildTerrainVisualMesh(*snapshot,{0,y,0});auto fluid=buildFluidSurface(*snapshot,{0,y,0});const auto& actual=result->slices[y+16];
   assert(expected.indices==actual.opaque.indices&&expected.vertices.size()==actual.opaque.vertices.size());
   for(std::size_t j=0;j<expected.vertices.size();++j){auto a=expected.vertices[j],b=actual.opaque.vertices[j];assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.u==b.u&&a.v==b.v&&a.normal==b.normal&&a.material==b.material);}
   assert(fluid.indices==actual.fluid.indices&&fluid.vertices.size()==actual.fluid.vertices.size());
  }
  ready=true;
 }else std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(ready&&!worker.outstanding());return 0;
}
const bool registered=test_harness::add("native_worker",run);
}
