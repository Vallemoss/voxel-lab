// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/horizon/HorizonWorker.hpp"
#include <cassert>
namespace {int run(){
 HorizonCache c;TerrainSettings flat{1337,0,0};TerrainRegionSet owner(flat),other(flat);
 assert(requestHorizon(c,flat,0,0,12));auto request=c.queue[5];auto old=c.revision;
 HorizonBuildResult result;result.key=request.key;result.step=request.step;result.revision=old;result.settings=flat;result.owner=&owner;
 result.mesh=buildHorizonMesh(flat,request.key[0],request.key[1],request.step);
 assert(requestHorizon(c,flat,1,0,12)&&c.revision!=old);
 assert(horizonResultCompatible(result,c,&owner)&&!horizonResultCompatible(result,c,&other));
 assert(commitAvailableHorizonMesh(c,request,c.revision,result.mesh)&&c.cursor==1&&c.queue[0].key==request.key&&horizonTileReady(c,request.key));
 assert(!commitAvailableHorizonMesh(c,request,c.revision,result.mesh));
 ++c.editRevision;assert(!horizonResultCompatible(result,c,&owner));--c.editRevision;
 c.volumeMode=true;assert(!horizonResultCompatible(result,c,&owner));c.volumeMode=false;
 ++c.settings.seed;assert(!horizonResultCompatible(result,c,&owner));return 0;
}const bool registered=test_harness::add("horizon_results_survive_view_changes_but_not_content_changes",run);}
