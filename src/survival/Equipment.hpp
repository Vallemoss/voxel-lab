// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Stack.hpp"

namespace survival {
enum class Slot : unsigned {
    Head, Chest, Legs, Feet, Right, Left, Ring1, Ring2, Amulet, Pick, Shovel, Axe, Pack, Count
};
constexpr bool accepts(Slot slot, Item item){
    if(slot>=Slot::Count||!known(item))return false;
    if(item==Item::Empty)return true;
    switch(slot){
        case Slot::Head:return item==Item::Helmet;
        case Slot::Chest:return item==Item::Chest;
        case Slot::Legs:return item==Item::Leggings;
        case Slot::Feet:return item==Item::Boots;
        case Slot::Left:case Slot::Right:return unsigned(item)/10==33;
        case Slot::Pick:return unsigned(item)/10==30;
        case Slot::Axe:return unsigned(item)/10==31;
        case Slot::Shovel:return unsigned(item)/10==32;
        case Slot::Pack:return item==Item::Pack;
        default:return false; // Jewelry slots are reserved.
    }
}
}
