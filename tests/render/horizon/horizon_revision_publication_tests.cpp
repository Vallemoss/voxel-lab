// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonCache.hpp"
#include <cassert>
namespace voxel_tests::horizon_revision_publication {
int run(){
 HorizonCache cache;TerrainSettings settings{1337,0,0,TerrainProfile::Classic};
 assert(requestHorizon(cache,settings,0,0,12));auto old=cache.revision;auto request=cache.queue.front();
 auto mesh=buildHorizonMesh(settings,request.key[0],request.key[1],request.step);assert(mesh.ready);
 assert(requestHorizon(cache,settings,1,0,12));assert(cache.revision!=old);
 assert(!commitHorizonMesh(cache,request,old,std::move(mesh))&&cache.cursor==0&&cache.tiles.empty());
 request=cache.queue.front();mesh=buildHorizonMesh(settings,request.key[0],request.key[1],request.step);
 assert(commitHorizonMesh(cache,request,cache.revision,std::move(mesh))&&cache.cursor==1);
 invalidateHorizon(cache,{0,0,0});assert(requestHorizon(cache,settings,1,0,12));
 auto editVersion=cache.revision;auto cursor=cache.cursor;
 for(int frame=0;frame<20;++frame)assert(requestHorizon(cache,settings,1,0,12)&&cache.revision==editVersion&&cache.cursor==cursor);
 invalidateHorizon(cache,{0,0,0});assert(requestHorizon(cache,settings,1,0,12)&&cache.revision!=editVersion);

return 0;
}
const bool registered=test_harness::add("horizon_revision_publication",run);
}
