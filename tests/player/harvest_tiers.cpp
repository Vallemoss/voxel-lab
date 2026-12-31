// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Harvest.hpp"
namespace {
int run(){
    using namespace survival;
    assert(checkStrike(BlockType::Stone,Item::WoodAxe)==Strike::WrongTool);
    assert(checkStrike(BlockType::OakLog,Item::Empty)==Strike::Allowed);
    StrikeLatch latch;
    assert(latch.press(BlockType::DiamondOre,Item::StonePick)==Strike::Recoil);
    assert(latch.press(BlockType::DiamondOre,Item::StonePick)==Strike::Invalid);
    latch={};
    for(unsigned i=0;i<BlockTypeCount;++i)
        if(isOre(BlockType(i)))assert(latch.press(BlockType(i),Item::CopperPick)==Strike::Allowed);
    assert(checkStrike(BlockType::Water,Item::CopperPick)==Strike::Invalid);
    return 0;
}
const bool registered=test_harness::add("harvest_tiers",run);
}
