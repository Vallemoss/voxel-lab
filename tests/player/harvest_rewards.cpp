// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Rewards.hpp"
namespace {
int run(){
    using namespace survival;
    World world;
    assert(ensureRegion(world,{0,0,0})&&ensureRegion(world,{1,0,0}));
    assert(setBlock(world,31,6,5,BlockType::Stone));
    assert(setBlock(world,31,7,5,BlockType::Torch));
    assert(setBlock(world,32,6,5,BlockType::TorchEast));
    auto hit=castBlockRay(world,{31,6,2},{0,0,1},6);
    auto rewards=harvestRewards(world,hit);
    Inventory bag;
    assert(rewards.torches==2&&rewards.offer(bag));
    assert(bag.count(Item::Torch)==2&&bag.count(Item::Cobblestone)==1);
    assert(applyBlockEdit(world,EditAction::Break,{31,6,2},{0,0,1}).status==EditStatus::Applied);
    assert(getBlock(world,31,7,5)==BlockType::Air&&getBlock(world,32,6,5)==BlockType::Air);
    for(unsigned n=0;n<BlockTypeCount;++n){
        const auto type=BlockType(n);
        assert((collectedItem(type)!=Item::Empty)==isRayTargetBlock(type));
    }
    assert(collectedItem(BlockType::SilverOre)==Item::RawSilver);
    assert(collectedItem(BlockType::DiamondOre)==Item::Diamond);
    return 0;
}
const bool registered=test_harness::add("harvest_rewards",run);
}
