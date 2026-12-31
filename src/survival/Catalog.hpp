// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Block.hpp"
#include <array>
#include <cstdint>

namespace survival {
// IDs are storage contracts. Display order and texture coordinates may change.
enum class Item : std::uint16_t {
    Empty=0, Grass=101, Dirt=102, Stone=103, Cobblestone=104, Planks=105,
    Log=106, Sand=107, Gravel=108, Torch=109, Leaves=110, MossStone=111,
    Coal=201, RawCopper=202, RawIron=203, RawSilver=204, RawGold=205,
    Emerald=206, Diamond=207, RawPlatinum=208, Stick=209, Fiber=210,
    CopperIngot=211, IronIngot=212, SilverIngot=213, GoldIngot=214, PlatinumIngot=215,
    WoodPick=301, StonePick=302, CopperPick=303,
    WoodAxe=311, StoneAxe=312, CopperAxe=313,
    WoodShovel=321, StoneShovel=322, CopperShovel=323,
    WoodSword=331, StoneSword=332, CopperSword=333,
    Helmet=401, Chest=402, Leggings=403, Boots=404, Pack=405
};
enum class RecipeId : std::uint16_t { OakPlanks=1 };
enum class EffectId : std::uint16_t { TorchFlame=1, Smoke=2 };
enum class EntityId : std::uint16_t { Player=1 };

struct Placeable { Item item; BlockType block; };
inline constexpr Placeable blocks[]{
    {Item::Grass,BlockType::Grass},{Item::Dirt,BlockType::Dirt},
    {Item::Stone,BlockType::Stone},{Item::Cobblestone,BlockType::Cobblestone},
    {Item::Planks,BlockType::OakPlanks},{Item::Log,BlockType::OakLog},
    {Item::Sand,BlockType::Sand},{Item::Gravel,BlockType::Gravel},
    {Item::Torch,BlockType::Torch},{Item::Leaves,BlockType::OakLeaves},
    {Item::MossStone,BlockType::MossyStone}
};
constexpr BlockType placedBlock(Item id){
    for(auto p:blocks)if(p.item==id)return p.block;
    return BlockType::Air;
}
constexpr Item collectedItem(BlockType block){
    const auto drop=brokenBlockDrop(block);
    for(auto p:blocks)if(p.block==drop)return p.item;
    switch(drop){
        case BlockType::CoalOre:return Item::Coal;
        case BlockType::CopperOre:return Item::RawCopper;
        case BlockType::IronOre:return Item::RawIron;
        case BlockType::SilverOre:return Item::RawSilver;
        case BlockType::GoldOre:return Item::RawGold;
        case BlockType::EmeraldOre:return Item::Emerald;
        case BlockType::DiamondOre:return Item::Diamond;
        case BlockType::PlatinumOre:return Item::RawPlatinum;
        default:return Item::Empty;
    }
}
constexpr bool known(Item id){
    const unsigned n=unsigned(id);
    return id==Item::Empty || placedBlock(id)!=BlockType::Air ||
           (n>=201&&n<=215) || (n>=301&&n<=333&&n%10>=1&&n%10<=3) ||
           (n>=401&&n<=405);
}
}
