// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Mining.hpp"
#include "Rewards.hpp"
#include "GroundItems.hpp"
#include <new>
#include <utility>

namespace survival {
struct HarvestEdit {
    EditResult edit;
    Wear wear=Wear::None;
    bool groundFull=false;
};

// Reserve both stacks and dirtied chunks before removing a support. No allocation
// is needed to publish rewards or spend the last tool use after a successful edit.
template<class Apply>
HarvestEdit harvestToGround(World& world,GroundItems& ground,Inventory& bag,
                            const Mining& mining,const Rewards& rewards,Apply apply){
    HarvestEdit result;
    GroundItems next;
    try{
        next=ground;
        if(!next.emit(mining.position,rewards.primary)||
           (rewards.torches&&!next.emit(mining.position,fresh(Item::Torch,rewards.torches)))){
            result.groundFull=true;
            return result;
        }
        for(unsigned i=0;i<rewards.torches;++i)markBlockChanged(world.changes,rewards.mounts[i]);
    }catch(const std::bad_alloc&){
        result.edit.status=EditStatus::AllocationFailed;
        return result;
    }
    result.edit=apply();
    if(result.edit.status==EditStatus::Applied){
        ground=std::move(next);
        result.wear=useTool(bag,mining.item,result.edit.before);
    }
    return result;
}
}
