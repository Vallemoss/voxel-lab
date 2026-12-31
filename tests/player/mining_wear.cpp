// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Mining.hpp"
namespace {
int run(){
    using namespace survival;
    Inventory bag;
    auto& tool=bag.equipment[unsigned(Slot::Pick)];
    tool={Item::WoodPick,1,2};
    assert(useTool(bag,tool.item,BlockType::IronOre)==Wear::None);
    assert(useTool(bag,tool.item,BlockType::Dirt)==Wear::None&&tool.uses==2);
    assert(useTool(bag,tool.item,BlockType::Stone)==Wear::Low&&tool.uses==1);
    assert(useTool(bag,tool.item,BlockType::Stone)==Wear::Broken&&tool.empty());
    assert(useTool(bag,Item::WoodPick,BlockType::Stone)==Wear::None&&bag.valid());
    return 0;
}
const bool registered=test_harness::add("mining_wear",run);
}
