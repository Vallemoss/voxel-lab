// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Construction.hpp"
#include "survival/Rewards.hpp"
namespace {
int run(){
    using namespace survival;
    Inventory bag;
    World w;
    GroundItems drops;
    assert(ensureRegion(w,{0,0,0})&&ensureRegion(w,{1,0,0}));
    assert(setBlock(w,31,2,3,BlockType::Stone));
    const RayVector origin{34,2,3},dir{-1,0,0};
    auto ray=castBlockRay(w,origin,dir,6);
    auto place=[&](BlockType b){return applyBlockEdit(w,EditAction::Place,origin,dir,b);};
    assert(placeFromStorage(bag,drops,Item::Torch,ray,place).status==EditStatus::NoAction);
    assert(bag.insert(fresh(Item::Torch)));
    assert(drops.emit({32,2,3},fresh(Item::Dirt)));
    assert(placeFromStorage(bag,drops,Item::Torch,ray,place).status==EditStatus::Occupied);
    assert(bag.count(Item::Torch)==1);
    drops={};
    assert(placeFromStorage(bag,drops,Item::Torch,ray,place).status==EditStatus::Applied);
    assert(bag.count(Item::Torch)==0&&getBlock(w,32,2,3)==BlockType::TorchEast);
    auto reward=harvestRewards(w,castBlockRay(w,origin,dir,6));
    assert(applyBlockEdit(w,EditAction::Break,origin,dir).status==EditStatus::Applied&&reward.offer(bag));
    assert(bag.count(Item::Torch)==1);
    auto failed=[](BlockType){EditResult r;r.status=EditStatus::PlayerOverlap;return r;};
    assert(placeFromStorage(bag,drops,Item::Torch,ray,failed).status==EditStatus::PlayerOverlap);
    assert(bag.count(Item::Torch)==1);
    return 0;
}
const bool registered=test_harness::add("construction_cost",run);
}
