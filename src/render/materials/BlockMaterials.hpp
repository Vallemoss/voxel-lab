// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Block.hpp"
#include "Atlas.hpp"
constexpr unsigned blockFaceLayer(BlockType type,unsigned normal) {
 if(isOre(type))return OreLayerBase+unsigned(type)-unsigned(BlockType::CoalOre);
 if(isWater(type))return 14;
 switch(type){
 case BlockType::OakLeaves:return 8;
 case BlockType::MossyStone:return 11;
 case BlockType::Grass:return normal==2?1:normal==3?2:0;
 case BlockType::Dirt:return 2;case BlockType::Stone:return 3;case BlockType::Cobblestone:return 12;
 case BlockType::OakPlanks:return 13;case BlockType::OakLog:return normal==2||normal==3?7:6;
 case BlockType::Sand:return 4;case BlockType::Gravel:return 5;case BlockType::Water:return 14;case BlockType::Lava:return 15;
 default:return 0;
 }
}
