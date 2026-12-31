// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Harvest.hpp"
#include "Shortcuts.hpp"

namespace survival {
constexpr Slot toolSlot(Tool tool){
    switch(tool){
        case Tool::Pick:return Slot::Pick;
        case Tool::Axe:return Slot::Axe;
        case Tool::Shovel:return Slot::Shovel;
        default:return Slot::Count;
    }
}
constexpr const char* toolLabel(Tool tool){
    switch(tool){
        case Tool::Pick:return "Pickaxe";
        case Tool::Axe:return "Axe";
        case Tool::Shovel:return "Shovel";
        default:return "Hand";
    }
}
struct ToolChoice {
    Tool manual=Tool::Hand;
    Tool next(){
        manual=Tool((unsigned(manual)+1)%4);
        return manual;
    }
    Item resolve(const Inventory& bag,const Shortcuts& keys,BlockType block)const{
        const auto slot=toolSlot(keys.automaticTools?material(block).preferred:manual);
        if(keys.combat||slot==Slot::Count)return Item::Empty;
        return bag.equipment[unsigned(slot)].item;
    }
};

// Starter recipes until the workstation UI is available. Never discard a replaced tool.
inline bool craftStarter(Inventory& bag,Tool kind){
    const auto slot=toolSlot(kind);
    if(slot==Slot::Count)return false;
    auto next=bag;
    auto& equipped=next.equipment[unsigned(slot)];
    const bool stone=next.count(Item::Cobblestone)>=3;
    if(!stone && tier(equipped.item)>Tier::Wood)return false;
    if(tier(equipped.item)>Tier::Stone)return false;
    if(!next.takeOne(Item::Planks))return false;
    for(unsigned n=0;n<3;++n)
        if(!next.takeOne(stone?Item::Cobblestone:Item::Planks))return false;
    if(!equipped.empty()&&!next.insert(equipped))return false;
    const Item wood=kind==Tool::Pick?Item::WoodPick:kind==Tool::Axe?Item::WoodAxe:Item::WoodShovel;
    equipped=fresh(stone?Item(unsigned(wood)+1):wood);
    bag=next;
    return true;
}
}
