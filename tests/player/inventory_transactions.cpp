// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Inventory.hpp"
namespace {
int run(){
using namespace survival;
    Inventory pack;
    assert(pack.capacity()==24 && pack.insert(fresh(Item::Log,64)));
    assert(pack.transfer(0,1,23) && pack.count(Item::Log)==64);
    assert(pack.transfer(1,0,23) && pack.slots[1].empty());
    assert(pack.insert(fresh(Item::StonePick)) && pack.transfer(1,0,1));
    auto old=pack;
    assert(!pack.transfer(1,0,5) && !pack.transfer(1,24,1) && pack==old);
    for(unsigned n=0;n<24;++n)pack.slots[n]=fresh(Item::Log,64);
    pack.slots[0].amount=63;
    old=pack;
    assert(!pack.insert(fresh(Item::Log,2)) && !pack.craftPlanks() && pack==old);
    pack.slots[0].amount=1;
    assert(pack.craftPlanks() && pack.count(Item::Planks)==4 && pack.valid());
    return 0;
}
const bool registered=test_harness::add("inventory_transactions",run);
}
