// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Inventory.hpp"
#include "world/Torch.hpp"
#include "world/World.hpp"
#include "player/BlockEditing.hpp"

namespace survival {
struct Rewards {
    Stack primary;
    std::array<GridPosition,5> mounts{};
    unsigned torches=0;

    bool offer(Inventory& bag)const{
        auto next=bag;
        if(!next.insert(primary)||(torches&&!next.insert(fresh(Item::Torch,torches))))return false;
        bag=next;
        return true;
    }
};

inline Rewards harvestRewards(const World& world,const RaycastResult& hit){
    Rewards result;
    if(hit.status!=RaycastStatus::Hit||hit.startedInBlock)return result;
    const Item item=collectedItem(hit.type);
    if(item==Item::Empty)return result;
    result.primary=fresh(item);
    if(!isOpaqueFullCube(hit.type))return result;
    constexpr GridPosition sides[]={{1,0,0},{-1,0,0},{0,1,0},{0,0,1},{0,0,-1}};
    for(auto side:sides){
        GridPosition p;
        if(adjacentBlockPosition(hit.block,side,p)&&getBlock(world,p.x,p.y,p.z)==mountedTorch(side))
            result.mounts[result.torches++]=p;
    }
    return result;
}
}
