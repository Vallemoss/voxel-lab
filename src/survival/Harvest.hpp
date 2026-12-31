// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Material.hpp"

namespace survival {
enum class Strike { Invalid, Allowed, WrongTool, Recoil };
constexpr Tool toolKind(Item item){
    if(accepts(Slot::Pick,item)&&item!=Item::Empty)return Tool::Pick;
    if(accepts(Slot::Axe,item)&&item!=Item::Empty)return Tool::Axe;
    if(accepts(Slot::Shovel,item)&&item!=Item::Empty)return Tool::Shovel;
    return Tool::Hand;
}
constexpr Tier tier(Item item){
    return toolKind(item)==Tool::Hand?Tier::None:Tier(unsigned(item)%10);
}
constexpr Strike checkStrike(BlockType block,Item item){
    const auto base=material(block);
    if(!base.ticks||!known(item))return Strike::Invalid;
    if(base.required==Tier::None)return Strike::Allowed;
    if(toolKind(item)!=base.preferred)return Strike::WrongTool;
    return tier(item)<base.required?Strike::Recoil:Strike::Allowed;
}
struct StrikeLatch {
    bool blocked=false;
    Strike press(BlockType block,Item item){
        if(blocked)return Strike::Invalid;
        const auto outcome=checkStrike(block,item);
        blocked=outcome!=Strike::Allowed;
        return outcome;
    }
};
}
