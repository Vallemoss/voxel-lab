// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "TestHarness.hpp"
#include "world/World.hpp"
#include "player/BlockEditing.hpp"
#include <cassert>
namespace {int run(){
 World world;assert(ensureRegion(world,{0,0,0}));
 assert(setBlock(world,4,2,4,BlockType::Stone)&&setBlock(world,3,2,4,BlockType::WaterFlow3));
 auto torch=applyBlockEdit(world,EditAction::Place,{1,2,4},{1,0,0},BlockType::Torch);
 assert(torch.status==EditStatus::Occupied);
 auto placed=applyBlockEdit(world,EditAction::Place,{1,2,4},{1,0,0},BlockType::Dirt);
 assert(placed.status==EditStatus::Applied&&placed.before==BlockType::WaterFlow3);
 assert(getBlock(world,3,2,4)==BlockType::Dirt);
 return 0;
}const bool registered=test_harness::add("solid_placement_displaces_water_without_underwater_torches",run);}
