// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/HorizonCoverage.hpp"
#include "render/horizon/HorizonFog.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::horizon_fog_bands {
int presentation(){
 Environment e;e.effectsEnabled=true;e.clock.phase=.5;
 auto day=horizonFogBands(e,true,false,12,160);
 assert(day.enabled&&day.readinessEnabled&&day.atmosphere[0]==104&&day.atmosphere[1]==160);
 assert(day.readiness[0]==104&&day.readiness[1]==160);
 assert(e.fogStart==32&&e.fogEnd==100);
 e.clock.phase=0;auto night=horizonFogBands(e,true,false,12,160);
 assert(day.color[0]>night.color[0]&&day.atmosphere==night.atmosphere&&day.readiness==night.readiness);
 e.clock.phase=.5;auto caveDay=horizonFogBands(e,true,true,12,160);
 e.clock.phase=0;auto caveNight=horizonFogBands(e,true,true,12,160);
 assert(caveDay.color==caveNight.color&&caveDay.color==night.color);
 e.fogEnabled=false;auto off=horizonFogBands(e,true,false,12,28);assert(!off.enabled&&!off.readinessEnabled);
 e.fogEnabled=true;e.effectsEnabled=false;assert(!horizonFogBands(e,true,false,12,28).enabled);
 e.effectsEnabled=true;auto ordinary=horizonFogBands(e,false,false,12,28);
 assert(ordinary.enabled&&!ordinary.readinessEnabled&&ordinary.atmosphere[0]==32&&ordinary.atmosphere[1]==100);
 assert(e.fogStart==32&&e.fogEnd==100);
 auto invalid=horizonFogBands(e,true,false,12,std::numeric_limits<float>::quiet_NaN());assert(invalid.readiness[1]==.25f);
 return 0;
}
int coverage(){
 TerrainSettings settings{1337,0,0,TerrainProfile::Classic};HorizonCache cache;
 std::map<HorizonKey,HorizonUploadStamp> uploads;
 auto state=[&]{return inspectHorizonCoverage(cache,[&](HorizonKey key)->std::optional<HorizonUploadStamp>{auto it=uploads.find(key);return it==uploads.end()?std::nullopt:std::optional(it->second);});};
 auto limit=[&]{const auto s=state();return horizonFogLimit(s.requested,verifiedResidentHorizonCoverage(s),0,0,30);};
 auto finish=[&]{while(advanceHorizon(cache,64,0)==HorizonProgress::Pending){}};
 Environment e;e.effectsEnabled=true;
 assert(requestHorizon(cache,settings,0,0,12));finish();assert(state().prepared==12&&state().presented==-1);
 auto pending=horizonFogBands(e,true,false,12,limit());assert(pending.atmosphere[1]==160&&pending.readiness[1]==28);
 for(const auto& [key,tile]:cache.tiles)uploads[key]={tile.serial,tile.mesh.step,tile.mesh.volumetric,true};
 assert(state().presented==12&&limit()==160);
 const auto expanded=approachHorizonFog(28,limit(),.016);assert(expanded>28&&expanded<160);
 assert(requestHorizon(cache,settings,0,0,32));assert(state().presented==12&&limit()<480);
 auto large=horizonFogBands(e,true,false,32,limit());assert(large.atmosphere[1]==480&&large.readiness[1]<480);
 assert(requestHorizon(cache,settings,0,0,12));assert(approachHorizonFog(480,limit(),.016)==160);
 assert(requestHorizon(cache,settings,1,0,12));assert(state().presented==7&&state().fallback==11&&verifiedResidentHorizonCoverage(state())==11&&limit()==160);
 // An absent or stale actual GPU upload withdraws certification despite ready CPU data.
 auto saved=uploads.at({1,0});uploads.erase({1,0});assert(verifiedResidentHorizonCoverage(state())==-1&&limit()==28);uploads[{1,0}]=saved;
 ++uploads[{1,0}].serial;assert(verifiedResidentHorizonCoverage(state())==-1&&limit()==28);uploads[{1,0}]=saved;
 invalidateHorizon(cache,{16,0,0});assert(state().presented==-1&&state().fallback==-1&&limit()==28);
 const auto serial=cache.serial,revision=cache.revision;const auto tileCount=cache.tiles.size();const auto payload=horizonPayloadBytes(cache);
 e.fogEnabled=false;assert(!horizonFogBands(e,true,false,12,limit()).enabled);
 assert(state().requested==12&&state().prepared==-1&&state().presented==-1);
 assert(cache.serial==serial&&cache.revision==revision&&cache.tiles.size()==tileCount&&horizonPayloadBytes(cache)==payload);
 e.fogEnabled=true;assert(horizonFogBands(e,true,false,12,limit()).readiness[1]==28);
 cache.wantVolume=true;settings.profile=TerrainProfile::Reaches;assert(requestHorizon(cache,settings,1,0,12));
 assert(cache.tiles.empty()&&state().fallback==-1&&state().presented==-1&&limit()==28);
 return 0;
}
const bool a=test_harness::add("horizon_fog_presentation_bands",presentation);
const bool b=test_harness::add("horizon_fog_presented_coverage",coverage);
}
