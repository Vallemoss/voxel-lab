// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "world/Fluid.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "persistence/Save.hpp"
#include <cassert>
#include <cmath>
namespace {int run(){
 assert(unsigned(BlockType::Water)==9&&unsigned(BlockType::TorchNorth)==15&&unsigned(BlockType::WaterFalling)==23&&unsigned(BlockType::OakLeaves)==32&&unsigned(BlockType::MossyStone)==33&&BlockTypeCount==34);
 assert(std::abs(SourceWaterHeight-.9)<1e-12&&ModelPixelsPerBlock==16);
 for(unsigned d=1;d<=7;++d){auto type=flowingWater(d);assert(isWater(type)&&isFluid(type)&&!isCollidableBlock(type)&&waterStrength(type)==8-d&&blockFaceLayer(type,2)==14);assert(fluidHeight(type)<SourceWaterHeight);}
 assert(flowingWater(0)==BlockType::Air&&flowingWater(8)==BlockType::Air);
 assert(fluidHeight(BlockType::Water,BlockType::Water)==1&&fluidHeight(BlockType::WaterFalling)==1);
 WorldSave save;for(int i=0;i<8;++i)save.edits.push_back({{i,0,0},i==7?BlockType::WaterFalling:flowingWater(i+1)});
 WorldSave decoded;assert(decodeWorldSave(encodeWorldSave(save),decoded)&&decoded.edits.size()==8);for(unsigned i=0;i<8;++i)assert(decoded.edits[i].type==save.edits[i].type);
 return 0;
}const bool registered=test_harness::add("water_states_keep_legacy_ids_source_height_and_saved_flow_levels",run);}
