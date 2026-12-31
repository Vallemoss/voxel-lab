// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "GroundItems.hpp"
#include "player/BlockEditing.hpp"

namespace survival {
// The caller supplies the same visual ray to the edit and the overlap check.
template<class Apply>
EditResult placeFromStorage(Inventory& bag,const GroundItems& drops,Item id,
                            const RaycastResult& hit,Apply apply){
    const auto block=placedBlock(id);
    if(block==BlockType::Air||!bag.count(id))return {};
    GridPosition target;
    if(hit.status==RaycastStatus::Hit&&adjacentBlockPosition(hit.block,hit.normal,target)&&drops.overlaps(target)){
        EditResult result;
        result.action=EditAction::Place;
        result.status=EditStatus::Occupied;
        return result;
    }
    const auto result=apply(block);
    if(result.status==EditStatus::Applied)bag.takeOne(id);
    return result;
}
}
