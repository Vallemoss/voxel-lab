// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonCoverage.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::horizon_presentation {
int run(){
 TerrainSettings settings{1337,0,0,TerrainProfile::Classic};HorizonCache cache;
 std::map<HorizonKey,HorizonUploadStamp> uploaded;
 auto inspect=[&]{return inspectHorizonCoverage(cache,[&](HorizonKey key)->std::optional<HorizonUploadStamp>{auto it=uploaded.find(key);return it==uploaded.end()?std::nullopt:std::optional(it->second);});};
 auto uploadAll=[&]{for(const auto& [key,tile]:cache.tiles)uploaded[key]={tile.serial,tile.mesh.step,tile.mesh.volumetric,true};};
 auto finish=[&]{while(advanceHorizon(cache,64,0)==HorizonProgress::Pending){};};
 assert(requestHorizon(cache,settings,0,0,12));finish();assert(cache.coverage==12);
 auto state=inspect();assert(state.requested==12&&state.prepared==12&&state.presented==-1);
 uploadAll();assert(inspect().presented==12);
 const auto compatibleSerial=cache.tiles.at({0,0}).serial;
 // Rapid F12/Shift-F12-style target changes preserve only compatible resident geometry.
 assert(requestHorizon(cache,settings,0,0,32));assert(inspect().requested==32&&inspect().presented==12);
 assert(cache.tiles.at({0,0}).serial==compatibleSerial&&cache.tiles.at({0,0}).preparedRevision==cache.revision);
 assert(advanceHorizon(cache,3,0)==HorizonProgress::Pending);assert(inspect().presented==12);
 assert(requestHorizon(cache,settings,0,0,12));assert(cache.coverage==12&&inspect().presented==12);
 // Ring8->9 retains finer detail. Newly exposed outer columns still require uploads.
 assert(requestHorizon(cache,settings,1,0,12));state=inspect();assert(state.prepared<12&&state.presented<12&&state.fallback>=state.presented);
 const auto oldSerial=cache.tiles.at({-8,0}).serial;finish();state=inspect();assert(state.prepared==12&&state.presented<12);
 assert(cache.tiles.at({-8,0}).serial==oldSerial);uploadAll();assert(inspect().presented==12);
 // Beyond the retention band, a new coarse upload must receive a new stamp.
 assert(requestHorizon(cache,settings,3,0,12));finish();assert(cache.tiles.at({-8,0}).serial!=oldSerial);uploadAll();assert(inspect().presented==12);
 assert(requestHorizon(cache,settings,1,0,12));finish();uploadAll();assert(inspect().presented==12);
 auto key=HorizonKey{1,0};uploaded[key].step=4;assert(inspect().presented==-1);uploadAll();uploaded[key].resident=false;assert(inspect().presented==-1);uploadAll();
 // Dirty edits withdraw both target and fallback coverage immediately, before replanning.
 invalidateHorizon(cache,{16,0,0});assert(inspect().presented==-1&&inspect().prepared==-1&&inspect().fallback==-1);
 assert(requestHorizon(cache,settings,1,0,12));auto request=cache.queue.front();auto revision=cache.revision;
 auto mesh=buildHorizonMesh(settings,request.key[0],request.key[1],request.step);
 auto wrong=mesh;wrong.step=4;assert(!commitHorizonMesh(cache,request,revision,std::move(wrong)));
 invalidateHorizon(cache,{16,0,0});assert(requestHorizon(cache,settings,1,0,12));
 assert(!commitHorizonMesh(cache,request,revision,std::move(mesh)));finish();assert(inspect().presented==-1);uploadAll();assert(inspect().presented==12);
 // Complete native owners can certify dirty proxy columns without clearing the
 // proxy queue. Removing any required owner immediately withdraws that cover.
 invalidateHorizon(cache,{16,0,0});std::set<HorizonKey> native=cache.dirty;
 const auto withNative=[&]{return inspectHorizonCoverage(cache,[&](HorizonKey k)->std::optional<HorizonUploadStamp>{auto i=uploaded.find(k);return i==uploaded.end()?std::nullopt:std::optional(i->second);},[&](HorizonKey k){return native.contains(k);});};
 assert(withNative().prepared==-1&&withNative().presented==12&&withNative().fallback==12&&!cache.dirty.empty());
 native.erase({1,0});assert(withNative().presented==-1&&withNative().fallback==-1);
 // Representation or profile changes cannot reuse a surface as a cave ceiling.
 cache.wantVolume=true;settings.profile=TerrainProfile::Reaches;assert(requestHorizon(cache,settings,1,0,12));assert(cache.tiles.empty()&&inspect().fallback==-1);
 auto stale=cache.revision;request=cache.queue.front();mesh=buildCaveHorizonMesh(settings,request.key[0],request.key[1]);
 cache.wantVolume=false;assert(requestHorizon(cache,settings,1,0,12));assert(!commitHorizonMesh(cache,request,stale,std::move(mesh))&&inspect().presented==-1);
 assert(!requestHorizon(cache,settings,std::numeric_limits<int>::max(),0,12));return 0;
}
const bool registered=test_harness::add("horizon_presentation",run);
}
