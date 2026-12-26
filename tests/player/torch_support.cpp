// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "world/TorchSupport.hpp"
#include "world/Torch.hpp"
#include "player/BlockEditing.hpp"
#include <cassert>
namespace {int supportTest(){
 World w;assert(ensureRegion(w,{0,0,0}));assert(setBlock(w,4,4,4,BlockType::Stone));
 assert(setBlock(w,4,5,4,BlockType::Torch));assert(setBlock(w,5,4,4,BlockType::TorchEast));
 auto e=applyBlockEdit(w,EditAction::Break,{4,4,7},{0,0,-1});assert(e.status==EditStatus::Applied);
 assert(getBlock(w,4,5,4)==BlockType::Air&&getBlock(w,5,4,4)==BlockType::Air);
 assert(setBlock(w,0,3,4,BlockType::TorchEast));assert(removeUnsupportedTorches(w,{0,3,4})==0);
 assert(ensureRegion(w,{-1,0,0}));assert(removeUnsupportedTorches(w,{0,3,4})==1);
 return 0;}const bool reg=test_harness::add("torch_support_removal_and_unknown_border",supportTest);}
