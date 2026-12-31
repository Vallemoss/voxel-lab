// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Stack.hpp"
namespace {
int run(){
using namespace survival;
    auto a=fresh(Item::CopperPick),b=a;
    --a.uses;
    assert(a.valid() && b.valid() && a.uses+1==b.uses);
    assert(!fresh(Item::WoodSword,2).valid() && !fresh(Item::Pack,2).valid());
    assert(fresh(Item::Coal,64).valid() && !fresh(Item::Coal,65).valid());
    assert(!fresh(Item(0xffff)).valid() && Stack{}.valid());
    assert((!Stack{Item::Stone,1,1}.valid()));
    a.uses=0;
    assert(!a.valid());
    return 0;
}
const bool registered=test_harness::add("item_stacks",run);
}
