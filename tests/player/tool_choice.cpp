// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/ToolChoice.hpp"
namespace {
int run(){
    using namespace survival;
    Inventory bag;
    Shortcuts keys;
    keys.select(8);
    ToolChoice choice;
    assert(!craftStarter(bag,Tool::Pick));
    assert(bag.insert(fresh(Item::Planks,13)));
    for(auto kind:{Tool::Pick,Tool::Shovel,Tool::Axe})assert(craftStarter(bag,kind));
    assert(choice.resolve(bag,keys,BlockType::Stone)==Item::WoodPick);
    assert(choice.resolve(bag,keys,BlockType::OakLog)==Item::WoodAxe);
    assert(choice.resolve(bag,keys,BlockType::Dirt)==Item::WoodShovel);
    keys.automaticTools=false;
    assert(choice.next()==Tool::Pick&&bag.insert(fresh(Item::Cobblestone,3)));
    assert(craftStarter(bag,choice.manual)&&bag.count(Item::WoodPick)==1);
    assert(choice.resolve(bag,keys,BlockType::Dirt)==Item::StonePick && keys.selected()==8);
    keys.combat=true;
    assert(choice.resolve(bag,keys,BlockType::Dirt)==Item::Empty);
    return 0;
}
const bool registered=test_harness::add("tool_choice",run);
}
