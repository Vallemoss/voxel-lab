// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "survival/Mining.hpp"
namespace {
int run(){
    using namespace survival;
    RaycastResult hit{RaycastStatus::Hit,{1,2,3},{0,1,0},BlockType::OakLog};
    for(unsigned fps:{30,60,144}){
        Mining mine;
        unsigned total=0;
        for(unsigned frame=1;frame<fps*2;++frame){
            const unsigned now=frame*120/fps;
            auto event=mine.update(hit,Item::WoodAxe,frame==1,true,false,now-total);
            total=now;
            if(event==Strike::Allowed)break;
        }
        assert(total==84 && !mine.active);
        assert(mine.update(hit,Item::WoodAxe,false,true,false,12)==Strike::Invalid);
    }
    Mining mine;
    mine.update(hit,Item::Empty,true,true,false,10);
    mine.update(hit,Item::Empty,false,false,false,10);
    assert(!mine.active);
    mine.update(hit,Item::Empty,true,true,true,10);
    mine.update(hit,Item::Empty,false,false,true,10);
    assert(mine.active&&mine.elapsed==20);
    hit.block.x++;
    mine.update(hit,Item::Empty,false,false,true,10);
    assert(!mine.active);
    for(unsigned n=0;n<8;++n){
        mine.update(hit,Item::Empty,n==0,true,false,n?21:1);
        assert(mine.stage()==n+1);
    }
    mine.update(hit,Item::Empty,false,false,false,1);
    assert(mine.stage()==0);
    hit.type=BlockType::DiamondOre;
    assert(mine.update(hit,Item::WoodPick,true,true,false,10)==Strike::Recoil);
    assert(mine.update(hit,Item::WoodPick,false,true,false,10)==Strike::Invalid);
    assert(!mine.active&&!mine.elapsed);
    return 0;
}
const bool registered=test_harness::add("mining_ticks",run);
}
