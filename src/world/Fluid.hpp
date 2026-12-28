// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Block.hpp"

inline constexpr int ModelPixelsPerBlock=16;
inline constexpr double SourceWaterHeight=14.4/ModelPixelsPerBlock;
inline constexpr double WaterTickSeconds=.25;
inline constexpr unsigned WaterSpreadDistance=7;
constexpr unsigned waterStrength(BlockType type){
 if(type==BlockType::Water||type==BlockType::WaterFalling)return 8;
 return type>=BlockType::WaterFlow1&&type<=BlockType::WaterFlow7?8-(unsigned(type)-unsigned(BlockType::WaterFlow1)+1):0;
}
constexpr BlockType flowingWater(unsigned distance){return distance>=1&&distance<=WaterSpreadDistance?BlockType(unsigned(BlockType::WaterFlow1)+distance-1):BlockType::Air;}
constexpr double fluidHeight(BlockType type,BlockType above=BlockType::Air){
 if(isWater(type))return isWater(above)||type==BlockType::WaterFalling?1.:SourceWaterHeight*waterStrength(type)/8.;
 return type==BlockType::Lava?1.:0.;
}
