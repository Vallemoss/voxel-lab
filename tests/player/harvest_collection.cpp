// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/HarvestEdit.hpp"
namespace {
int run(){
    using namespace survival;
    for(int x:{-1,15,31}){
        World w;
        assert(ensureRegion(w,{-1,0,0})&&ensureRegion(w,{0,0,0})&&ensureRegion(w,{1,0,0}));
        assert(setBlock(w,x,3,4,BlockType::Stone));
        assert(setBlock(w,x+1,3,4,BlockType::TorchEast));
        assert(setBlock(w,x,2,4,BlockType::Dirt));
        const RayVector eye{double(x),3,7},dir{0,0,-1};
        const auto hit=castBlockRay(w,eye,dir,6);
        Inventory bag;
        auto& pick=bag.equipment[unsigned(Slot::Pick)];
        pick={Item::WoodPick,1,1};
        Mining mining;
        assert(mining.update(hit,pick.item,true,true,false,999)==Strike::Allowed);
        const auto rewards=harvestRewards(w,hit);
        assert(rewards.torches==1);
        GroundItems drops;
        for(unsigned i=0;i<DropLimit-1;++i)
            assert(drops.emit({int(i)*2,7,6},fresh(Item::Dirt,64)));
        auto apply=[&]{return applyBlockEdit(w,EditAction::Break,eye,dir,BlockType::Grass,6);};
        assert(harvestToGround(w,drops,bag,mining,rewards,apply).groundFull);
        assert(drops.entries.size()==DropLimit-1&&pick.uses==1&&getBlock(w,x,3,4)==BlockType::Stone);
        drops={};
        auto cancel=[](){EditResult e;e.status=EditStatus::WriteRejected;return e;};
        assert(harvestToGround(w,drops,bag,mining,rewards,cancel).wear==Wear::None);
        assert(drops.entries.empty()&&pick.uses==1);
        const auto result=harvestToGround(w,drops,bag,mining,rewards,apply);
        assert(result.edit.status==EditStatus::Applied&&result.wear==Wear::Broken);
        assert(getBlock(w,x+1,3,4)==BlockType::Air&&drops.entries.size()==2);
        assert(drops.advance(w,bag,{double(x),2.5,4},120)==2);
        assert(bag.count(Item::Torch)==1&&bag.count(Item::Cobblestone)==1&&drops.entries.empty());
    }
    return 0;
}
const bool registered=test_harness::add("harvest_collection",run);
}
