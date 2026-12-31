// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Inventory.hpp"

namespace survival {
struct Shortcuts {
    bool combat=false, automaticTools=true;
    unsigned buildSlot=0, combatSlot=0;
    std::array<unsigned,9> abilities{};
    bool operator==(const Shortcuts&)const=default;
    bool valid()const{
        for(auto skill:abilities)if(skill)return false;
        return buildSlot<9&&combatSlot<9;
    }
    unsigned selected()const{return combat?combatSlot:buildSlot;}
    void select(unsigned slot){
        if(slot<9)(combat?combatSlot:buildSlot)=slot;
    }
    Item item()const{return combat||buildSlot>=9?Item::Empty:blocks[buildSlot].item;}
    // References follow item identity across stack moves and splits.
    unsigned unavailable(const Inventory& bag,bool developer)const{
        if(combat)return 511;
        if(developer)return 0;
        unsigned mask=0;
        for(unsigned n=0;n<9;++n)if(!bag.count(blocks[n].item))mask|=1u<<n;
        return mask;
    }
};
}
