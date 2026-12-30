// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cstdint>
// Stable appended IDs; world files store these numeric values as one byte.
enum class BlockType : std::uint8_t {
 Air=0,Grass=1,Dirt=2,Stone=3,Cobblestone=4,OakPlanks=5,OakLog=6,Sand=7,Gravel=8,Water=9,Lava=10,Torch=11,TorchEast=12,TorchWest=13,TorchSouth=14,TorchNorth=15,
 WaterFlow1=16,WaterFlow2=17,WaterFlow3=18,WaterFlow4=19,WaterFlow5=20,WaterFlow6=21,WaterFlow7=22,WaterFalling=23,
 CoalOre=24, CopperOre=25, IronOre=26, SilverOre=27, GoldOre=28, EmeraldOre=29, DiamondOre=30, PlatinumOre=31, OakLeaves=32, MossyStone=33
};
inline constexpr unsigned BlockTypeCount=34;
constexpr bool isKnownBlock(BlockType type){return static_cast<unsigned>(type)<BlockTypeCount;}
constexpr bool isWater(BlockType type){return type==BlockType::Water||(type>=BlockType::WaterFlow1&&type<=BlockType::WaterFalling);}
constexpr bool isFluid(BlockType type){return isWater(type)||type==BlockType::Lava;}
constexpr bool isOre(BlockType type){return type>=BlockType::CoalOre&&type<=BlockType::PlatinumOre;}
constexpr bool isOpaqueFullCube(BlockType type){return type==BlockType::MossyStone||type==BlockType::OakLeaves||isOre(type)||(static_cast<unsigned>(type)>=1&&static_cast<unsigned>(type)<=8);}
constexpr bool isCollidableBlock(BlockType type){return isOpaqueFullCube(type)||!isKnownBlock(type);}
constexpr bool isTorch(BlockType type){return static_cast<unsigned>(type)>=11&&static_cast<unsigned>(type)<=15;}
constexpr bool isRayTargetBlock(BlockType type){return isOpaqueFullCube(type)||isTorch(type);}
constexpr BlockType brokenBlockDrop(BlockType type){return type==BlockType::Stone?BlockType::Cobblestone:isTorch(type)?BlockType::Torch:isOpaqueFullCube(type)?type:BlockType::Air;}
constexpr const char* blockName(BlockType type){
 if(isWater(type))return "Water";
 switch(type){
 case BlockType::Air:return "Air";case BlockType::Grass:return "Grass";case BlockType::Dirt:return "Dirt";
 case BlockType::Stone:return "Stone";case BlockType::Cobblestone:return "Cobblestone";case BlockType::OakPlanks:return "Oak Planks";
 case BlockType::MossyStone:return "Mossy Stone";
 case BlockType::OakLeaves:return "Oak Leaves";case BlockType::OakLog:return "Oak Log";case BlockType::Sand:return "Sand";case BlockType::Gravel:return "Gravel";
 case BlockType::Torch:case BlockType::TorchEast:case BlockType::TorchWest:case BlockType::TorchSouth:case BlockType::TorchNorth:return "Torch";
 case BlockType::Water:return "Water";case BlockType::Lava:return "Lava";
 case BlockType::CoalOre:return "Coal Ore";
 case BlockType::CopperOre:return "Copper Ore";
 case BlockType::IronOre:return "Iron Ore";
 case BlockType::SilverOre:return "Silver Ore";
 case BlockType::GoldOre:return "Gold Ore";
 case BlockType::EmeraldOre:return "Emerald Ore";
 case BlockType::DiamondOre:return "Diamond Ore";
 case BlockType::PlatinumOre:return "Platinum Ore";
 default:return "Unknown";
 }
}
