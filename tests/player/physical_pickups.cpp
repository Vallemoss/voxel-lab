// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/GroundItems.hpp"
namespace {
int run(){
    using namespace survival;
    GroundItems drops;
    Inventory bag;
    World w;
    assert(ensureRegion(w,{0,0,0}));
    for(int x=1;x<12;++x)for(int z=1;z<12;++z)assert(setBlock(w,x,2,z,BlockType::Stone));
    assert(drops.emit({5,6,5},fresh(Item::Dirt,2)));
    assert(drops.emit({6,6,5},fresh(Item::Dirt,3)));
    assert(drops.valid()&&drops.entries.size()==1&&drops.entries.front().stack.amount==5);
    for(auto& slot:bag.slots)slot=fresh(Item::Dirt,64);
    for(unsigned i=24;i<32;++i)bag.slots[i]={};
    assert(drops.advance(w,bag,{5,2.5,5},240)==0);
    const auto p=drops.entries.front().position;
    assert(p[1]>=2.6399&&p[1]<2.641);
    bag.slots[0].amount=62;
    assert(drops.advance(w,bag,{p[0],2.5,p[2]},20)==2);
    assert(drops.entries.front().stack.amount==3);
    bag.slots[1]={};
    assert(drops.advance(w,bag,{p[0],2.5,p[2]},20)==3&&drops.entries.empty());
    assert(drops.emit({30,7,5},fresh(Item::RawIron)));
    const auto before=drops;
    drops.advance(w,bag,{200,6,5},50);
    assert(drops==before);
    drops.advance(w,bag,{6,6,5},240);
    assert(drops.entries.front().position[0]<31.5&&drops.valid());
    return 0;
}
const bool registered=test_harness::add("physical_pickups",run);
}
