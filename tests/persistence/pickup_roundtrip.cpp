// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "persistence/Save.hpp"
namespace {
int run(){
    using namespace survival;
    WorldSave save;
    save.session.emplace();
    WorldSave prefs;
    for(auto tool:{Tool::Hand,Tool::Pick,Tool::Axe,Tool::Shovel}){
        save.session->manualTool=tool;
        save.session->tapMining=true;
        assert(decodeWorldSave(encodeWorldSave(save),prefs));
        assert(prefs.session==save.session&&prefs.ground.entries.empty());
    }
    save.session.emplace();
    auto& bag=save.session->inventory;
    for(unsigned i=0;i<bag.capacity();++i)bag.slots[i]=fresh(Item::Dirt,64);
    bag.slots[0].amount=62;
    assert(save.ground.emit({32,5,3},fresh(Item::Dirt,5)));
    auto data=encodeWorldSave(save);
    WorldSave restored;
    assert(data.size()==28+SessionBytes+8+DropBytes&&decodeWorldSave(data,restored));
    assert(restored.ground==save.ground);
    data.back()^=1;
    assert(!decodeWorldSave(data,restored));
    data.pop_back();
    assert(!decodeWorldSave(data,restored)&&restored.ground==save.ground);
    auto& drops=restored.ground;
    World w;
    assert(ensureRegion(w,{0,0,0}));
    const CollisionVector feet{31.8,4.35,3};
    auto& inventory=restored.session->inventory;
    assert(!drops.advance(w,inventory,feet,100)&&drops==save.ground);
    assert(ensureRegion(w,{1,0,0}));
    drops.entries.front().delay=0;
    assert(drops.advance(w,inventory,feet,1)==2);
    assert(inventory.slots[0].amount==64&&drops.entries.front().stack.amount==3);
    assert(decodeWorldSave(encodeWorldSave(restored),save));
    save.session->inventory.slots[1]={};
    assert(save.ground.advance(w,save.session->inventory,feet,1)==3);
    assert(save.ground.entries.empty()&&save.session->inventory.slots[1].amount==3);
    assert(decodeWorldSave(encodeWorldSave(save),restored));
    assert(restored.ground.nextId==2&&!restored.ground.advance(w,restored.session->inventory,feet,1));
    assert(save.ground.emit({31,5,3},fresh(Item::Dirt)));
    save.ground.entries.push_back(save.ground.entries.front());
    assert(!validWorldSave(save));
    return 0;
}
const bool registered=test_harness::add("pickup_roundtrip",run);
}
