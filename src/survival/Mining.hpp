// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "ToolChoice.hpp"
#include "player/Raycast.hpp"

namespace survival {
struct Mining {
    GridPosition position{};
    BlockType block=BlockType::Air;
    Item item=Item::Empty;
    unsigned elapsed=0,required=0;
    bool active=false;
    StrikeLatch gate;

    unsigned stage()const{
        return active&&required?std::min(8u,1u+8*elapsed/required):0u;
    }
    bool matches(const RaycastResult& hit)const{
        return hit.status==RaycastStatus::Hit&&!hit.startedInBlock&&hit.distance<=BlockSelectionReach&&
            hit.block.x==position.x&&hit.block.y==position.y&&hit.block.z==position.z&&hit.type==block;
    }
    // An edge starts one attempt. A held button cannot restart a rejected strike.
    Strike update(const RaycastResult& hit,Item current,bool press,bool held,bool toggle,unsigned ticks){
        if(active&&toggle&&press){*this={};return Strike::Invalid;}
        if(!active){
            if(!press)return Strike::Invalid;
            *this={};
            position=hit.block;
            block=hit.type;
            if(!matches(hit))return Strike::Invalid;
            item=current;
            const auto result=gate.press(block,item);
            if(result!=Strike::Allowed)return result;
            required=workTicks(material(block),toolKind(item),tier(item));
            active=true;
        }
        if((!toggle&&!held)||!matches(hit)||current!=item){*this={};return Strike::Invalid;}
        elapsed+=std::min(ticks,required-elapsed);
        if(elapsed!=required)return Strike::Invalid;
        active=false;
        return Strike::Allowed;
    }
};
}
