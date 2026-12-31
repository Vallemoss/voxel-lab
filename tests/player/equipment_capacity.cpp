// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Inventory.hpp"
namespace {
int run(){
using namespace survival;
    Inventory bag;
    assert(bag.equipment.size()==13 && bag.insert(fresh(Item::Pack)));
    assert(!bag.equip(0,Slot::Head) && bag.equip(0,Slot::Pack) && bag.capacity()==32);
    assert(bag.insert(fresh(Item::WoodPick)) && bag.equip(0,Slot::Pick));
    assert(bag.insert(fresh(Item::StonePick)) && bag.count(Item::StonePick)==1);
    assert(!bag.equip(0,Slot::Axe) && bag.transfer(0,31,1));
    const auto old=bag;
    assert(!bag.equip(0,Slot::Pack) && bag==old);
    assert(bag.transfer(31,0,1) && bag.equip(1,Slot::Pack) && bag.capacity()==24);
    assert(!bag.equip(0,Slot::Count) && bag.valid());
    assert(!accepts(Slot::Ring1,Item::Helmet));
    return 0;
}
const bool registered=test_harness::add("equipment_capacity",run);
}
