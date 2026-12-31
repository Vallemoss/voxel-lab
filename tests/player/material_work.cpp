// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Material.hpp"
namespace {
int run(){
using namespace survival;
    for(unsigned i=0;i<BlockTypeCount;++i){
        const auto b=BlockType(i);
        assert(bool(material(b).ticks)==isRayTargetBlock(b));
        assert(bool(material(b).resistance)==isRayTargetBlock(b));
    }
    const auto dirt=material(BlockType::Dirt),stone=material(BlockType::Stone);
    assert(dirt.ticks<stone.ticks);
    assert(workTicks(dirt,Tool::Shovel,Tier::Wood)<dirt.ticks);
    assert(workTicks(dirt,Tool::Pick,Tier::Copper)==dirt.ticks);
    assert(workTicks(stone,Tool::Pick,Tier::Copper)<workTicks(stone,Tool::Pick,Tier::Wood));
    return 0;
}
const bool registered=test_harness::add("material_work",run);
}
