// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonCache.hpp"
#include <cassert>
namespace {int run(){
 for(int ring=0;ring<=32;++ring)for(int retained:{0,1,2,4}){
  const int nominal=ring<=8?1:ring<=16?2:4;assert(surfaceHorizonStep(ring,retained)<=nominal);
 }
 assert(surfaceHorizonStep(9,1)==1&&surfaceHorizonStep(10,1)==1&&surfaceHorizonStep(11,1)==2);
 assert(surfaceHorizonStep(17,2)==2&&surfaceHorizonStep(18,2)==2&&surfaceHorizonStep(19,2)==4);
 for(int radius:{12,16,24,32}){
  HorizonCache c;TerrainSettings flat{1337,0,0};assert(requestHorizon(c,flat,0,0,radius));
  HorizonMesh mesh;mesh.ready=true;mesh.step=1;mesh.chunkX=8;mesh.chunkZ=0;
  c.tiles[{8,0}]={mesh,7,c.revision};assert(requestHorizon(c,flat,-1,0,radius));
  assert(desiredHorizonStep(c,{8,0})==1);
  for(const auto& request:c.queue)assert((request.key!=HorizonKey{8,0}));
  assert(requestHorizon(c,flat,0,0,radius)&&desiredHorizonStep(c,{8,0})==1);
  invalidateHorizon(c,{128,0,0});assert(requestHorizon(c,flat,0,0,radius));bool queued=false;
  for(const auto& request:c.queue){queued|=request.key==HorizonKey{8,0};}
  assert(queued);
 }
 return 0;
}const bool registered=test_harness::add("surface_lod_hysteresis_retains_finer_detail",run);}
