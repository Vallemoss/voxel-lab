// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Shortcuts.hpp"
namespace {
int run(){
using namespace survival;
    Inventory bag;
    Shortcuts keys;
    keys.select(8);
    assert(keys.unavailable(bag,false)==511 && keys.unavailable(bag,true)==0);
    assert(bag.insert(fresh(Item::Torch,2)) && bag.transfer(0,7,1));
    assert(keys.item()==Item::Torch && keys.unavailable(bag,false)==255);
    keys.combat=true;
    keys.select(4);
    assert(keys.item()==Item::Empty && keys.unavailable(bag,true)==511);
    keys.combat=false;
    assert(keys.selected()==8 && keys.combatSlot==4 && keys.valid());
    assert(bag.takeOne(Item::Torch)&&bag.takeOne(Item::Torch));
    assert(keys.unavailable(bag,false)==511);
    keys.abilities[4]=1;
    assert(!keys.valid());
    return 0;
}
const bool registered=test_harness::add("shortcut_contexts",run);
}
