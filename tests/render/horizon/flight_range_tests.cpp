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
 // Roof over a stone floor, with a single opening overhead.
 std::vector<BlockType> cells(18*18*515,BlockType::Air);
 auto put=[&](int x,int y,int z,BlockType type){cells[x+1+18*(z+1+18*(y+257))]=type;};
 for(int z=-1;z<=16;++z)for(int x=-1;x<=16;++x){
    put(x,0,z,BlockType::Stone);
    put(x,2,z,BlockType::Stone);
 }
 put(8,2,8,BlockType::Air);
 auto scattered=[&](){
    const auto mesh=meshExactCells({},cells);
    for(auto v:mesh.vertices)if((v.flags&7)==2 && ((v.flags>>11)&15)==10)return true;
    return false;
 };
 assert(scattered());
 put(8,2,8,BlockType::Stone);
 assert(!scattered());
 // A sideways glance preserves momentum, a later turn reranks for the new view.
 FlightRange turn;
 HorizonCache moving;
 moving.revision=1;
 turn.prioritize(moving);
 moving.centerX=1;
 ++moving.revision;
 moving.queue={{{-4,0},1},{{6,0},1}};
 turn.heading={1,0};
 turn.prioritize(moving);
 std::swap(moving.queue[0],moving.queue[1]);
 turn.clock=.1;
 turn.heading={0,1};
 turn.prioritize(moving);
 assert(moving.queue.front().key[0]==6);
 turn.clock=1.;
 turn.heading={-1,0};
 turn.prioritize(moving);
 assert(moving.queue.front().key[0]==-4);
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
