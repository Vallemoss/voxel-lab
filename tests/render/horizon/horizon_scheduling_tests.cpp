// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonCache.hpp"
#include <cassert>
namespace voxel_tests::horizon_scheduling {
int run(){
 HorizonCache a,b;auto settings=terrainPreset(TerrainProfile::Reaches,1337);
 assert(horizonWorkBudget(a)==4);assert(requestHorizon(a,settings,-1,0,12)&&requestHorizon(b,settings,-1,0,12));
 while(a.cursor<a.queue.size())assert(advanceHorizon(a,4,0)!=HorizonProgress::Failed);
 while(b.cursor<b.queue.size()){
  auto budget=horizonWorkBudget(b);assert(budget==4||budget==16);assert(horizonWorkBudget(b,true)==4);
  assert(advanceHorizon(b,budget,0)!=HorizonProgress::Failed);
 }
 assert(a.coverage==b.coverage&&a.tiles.size()==b.tiles.size()&&horizonPayloadBytes(a)==horizonPayloadBytes(b));
 for(const auto& [key,tile]:a.tiles){
  const auto& x=tile.mesh;const auto& y=b.tiles.at(key).mesh;assert(x.indices==y.indices&&x.vertices.size()==y.vertices.size());
  for(std::size_t i=0;i<x.vertices.size();++i){auto p=x.vertices[i],q=y.vertices[i];assert(p.x==q.x&&p.y==q.y&&p.z==q.z&&p.u==q.u&&p.v==q.v&&p.flags==q.flags);}
 }
 assert(horizonWorkBudget(b)==4);
return 0;
}
const bool registered=test_harness::add("horizon_scheduling",run);
}
