// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "world/Torch.hpp"
#include "world/World.hpp"
#include "player/BlockEditing.hpp"
#include "persistence/Save.hpp"
#include <cassert>
namespace {int torchTest(){
 World w;assert(ensureRegion(w,{0,0,0}));assert(setBlock(w,2,2,2,BlockType::Stone));
 auto e=applyBlockEdit(w,EditAction::Place,{2,4,2},{0,-1,0},BlockType::Torch);
 assert(e.status==EditStatus::Applied&&e.after==BlockType::Torch&&e.position.y==3);
 auto r=castBlockRay(w,{2,5,2},{0,-1,0},6);assert(r.status==RaycastStatus::Hit&&r.type==BlockType::Torch&&r.distance>1.5);
 r=castBlockRay(w,{2.4,5,2},{0,-1,0},6);assert(r.type==BlockType::Stone);
 assert(!isCollidableBlock(BlockType::Torch)&&!isOpaqueFullCube(BlockType::Torch));
 assert(mountedTorch({1,0,0})==BlockType::TorchEast&&mountedTorch({0,-1,0})==BlockType::Air);
 WorldSave s;for(int i=11;i<16;++i)s.edits.push_back({{i,0,0},static_cast<BlockType>(i)});
 WorldSave restored;assert(decodeWorldSave(encodeWorldSave(s),restored)&&restored.edits.size()==5);
 for(unsigned i=0;i<5;++i)assert(restored.edits[i].type==s.edits[i].type);
 return 0;}const bool reg=test_harness::add("torch_shapes_placement_and_save",torchTest);}
