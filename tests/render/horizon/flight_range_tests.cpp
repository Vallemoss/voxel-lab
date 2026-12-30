// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/horizon/FlightRange.hpp"
#include <cassert>
namespace {
int run(){
 FlightRange f;
 for(int r:{12,16,24,32}) {
    f.reset(r);
    assert(f.view==16*r && f.ready[3]==16*r);
    f.exclude({-4,0},-.5,-.5);
    assert(f.ready[1]==46 && f.ready[0]==16*r);
    f.exclude({1,1},-.5,-.5);
    assert(f.ready[0]==f.ready[2] && f.ready[0]<21);
    f.exclude({-1,-1},-.5,-.5);
    for(float d:f.ready) assert(d==.25f);
 }
 HorizonCache c;
 c.revision=1;
 for(int i=-10;i<=10;++i)c.queue.push_back({{i,0},1});
 f.heading={1,0};
 f.prioritize(c);
 assert(c.queue[0].key[0]==0 && c.queue[5].key[0]>0);
 c.cursor=5;
 f.heading={-1,0};
 f.prioritize(c);
 assert(c.queue[5].key[0]<0);
 std::set<HorizonKey> unique;
 for(auto job:c.queue)assert(unique.insert(job.key).second);
 f.reset(32);
 f.exclude({-5,0},7.5,7.5);
 assert(f.ready[0]==512 && f.ready[1]==70 && f.ready[2]==512 && f.ready[3]==512);
 HorizonCache spare;
 spare.exactVoxels=true;
 spare.spareBudget=25*1024;
 TerrainSettings settings;
 for(int i=0;i<=20;++i){
    assert(requestHorizon(spare,settings,i%2,0,12));
    assert(spare.queue.size()==(i==0?625:i==1?25:0));
    for(auto job:spare.queue){
        auto& tile=spare.tiles[job.key];
        tile.mesh.step=1;
        tile.uploadedBytes=1024;
    }
    assert(spare.spareBytes<=spare.spareBudget);
 }
 invalidateHorizon(spare,{13*16,0,0});
 assert(requestHorizon(spare,settings,0,0,12));
 assert(!spare.tiles.contains({13,0}));
 assert(requestHorizon(spare,settings,0,0,16));
 assert(!spare.spareBytes);
 return 0;
}
const bool registered=test_harness::add("flight_range_tests",run);
}
