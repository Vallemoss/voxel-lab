// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Equipment.hpp"

namespace survival {
enum class Tool { Hand, Pick, Shovel, Axe };
enum class Tier { None, Wood, Stone, Copper };

struct Material {
    unsigned ticks=0; // Base work at 120 Hz
    Tool preferred=Tool::Hand;
    Tier required=Tier::None;
    unsigned resistance=0;
};

constexpr Material material(BlockType b){
    using enum BlockType;
    if(isTorch(b))return {12,Tool::Hand,Tier::None,1};
    switch(b){
        case OakLeaves:return {18,Tool::Hand,Tier::None,1};
        case Sand:return {42,Tool::Shovel,Tier::None,2};
        case Dirt:return {54,Tool::Shovel,Tier::None,3};
        case Grass:return {66,Tool::Shovel,Tier::None,3};
        case Gravel:return {72,Tool::Shovel,Tier::None,4};
        case OakLog:return {168,Tool::Axe,Tier::None,6};
        case OakPlanks:return {120,Tool::Axe,Tier::None,5};
        case Stone:case Cobblestone:case MossyStone:
            return {270,Tool::Pick,Tier::Wood,9};
        case CoalOre:return {210,Tool::Pick,Tier::Wood,8};
        case CopperOre:return {300,Tool::Pick,Tier::Stone,10};
        case IronOre:case SilverOre:return {330,Tool::Pick,Tier::Stone,11};
        case GoldOre:case EmeraldOre:return {360,Tool::Pick,Tier::Copper,12};
        case DiamondOre:case PlatinumOre:return {420,Tool::Pick,Tier::Copper,14};
        default:return {};
    }
}
constexpr unsigned workTicks(Material base,Tool tool,Tier tier){
    if(tool==Tool::Hand||tool!=base.preferred)return base.ticks;
    const unsigned speed=1+unsigned(tier);
    return (base.ticks+speed-1)/speed;
}
}
