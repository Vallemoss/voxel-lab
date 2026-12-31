// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Catalog.hpp"
namespace {
int run(){
using namespace survival;
    for(auto p:blocks){
        assert(known(p.item) && placedBlock(p.item)==p.block);
        assert(collectedItem(p.block)==(p.item==Item::Stone?Item::Cobblestone:p.item));
    }
    for(unsigned i=0;i<BlockTypeCount;++i){
        auto type=BlockType(i);
        if(isWater(type))assert(collectedItem(type)==Item::Empty);
        if(isTorch(type))assert(collectedItem(type)==Item::Torch);
        if(isOpaqueFullCube(type))assert(known(collectedItem(type)) && collectedItem(type)!=Item::Empty);
    }
    assert(!known(Item(310)) && !known(Item(65535)));
    assert(collectedItem(BlockType::DiamondOre)==Item::Diamond);
    return 0;
}
const bool registered=test_harness::add("content_identity",run);
}
