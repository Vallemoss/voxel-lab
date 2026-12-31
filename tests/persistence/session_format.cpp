// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "persistence/Save.hpp"
#include <limits>
namespace {
int run(){
using namespace survival;
    WorldSave save, result;
    save.edits.push_back({{-1,1,7},BlockType::Stone});
    auto& state=save.session.emplace();
    state.feet={-138.75,31.625,175.125};
    state.phase=.732;state.yaw=-173.5f;state.pitch=14.75f;
    state.health=12;state.stamina=90;state.mana=23;
    state.shortcuts={true,false,8,3};state.invertY=state.toggleSprint=true;
    state.inventory.equipment[unsigned(Slot::Pack)]=fresh(Item::Pack);
    state.inventory.equipment[unsigned(Slot::Pick)]={Item::CopperPick,1,128};
    state.inventory.slots[31]=fresh(Item::RawIron,55);
    auto bytes=encodeWorldSave(save);
    assert(bytes.size()==41+SessionBytes&&bytes[4]==2);
    assert(decodeWorldSave(bytes,result)&&result.session==state&&encodeWorldSave(result)==bytes);
    for(unsigned n=0;n<bytes.size();++n){
        assert(!decodeWorldSave(std::span(bytes).first(n),result));
        bytes[n]^=1;
        assert(!decodeWorldSave(bytes,result));
        bytes[n]^=1;
    }
    assert(result.session==state);
    state.shortcuts.buildSlot=9;
    assert(encodeWorldSave(save).empty());
    state.shortcuts.buildSlot=0;
    state.feet[2]=std::numeric_limits<double>::infinity();
    assert(encodeWorldSave(save).empty());
    return 0;
}
const bool registered=test_harness::add("session_format",run);
}
