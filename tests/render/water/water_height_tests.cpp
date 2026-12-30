// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/water/FluidSurface.hpp"
#include "world/Fluid.hpp"
#include <cassert>
#include <cmath>
namespace {int run(){
 TerrainRegionSet s(TerrainSettings{1337,0,0});assert(activateTerrainRegion(s,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(s.active,8,5,8,BlockType::Water));auto m=buildFluidSurface(s,{0,0,0});assert(m.ready&&m.waterIndices==36);
 float top=-100;for(const auto& v:m.vertices)top=std::max(top,v.y);assert(std::abs(top-5.4f)<1e-5);
 assert(setBlock(s.active,8,6,8,BlockType::Water));m=buildFluidSurface(s,{0,0,0});assert(m.ready&&m.waterIndices==60);
 assert(setBlock(s.active,8,6,8,BlockType::Air));assert(setBlock(s.active,9,5,8,BlockType::WaterFlow4));m=buildFluidSurface(s,{0,0,0});assert(m.ready);
 bool partial=false;for(const auto& v:m.vertices){assert((v.flags>>3)==14);if(std::abs(v.y-4.95f)<1e-5)partial=true;}assert(partial);
 assert(setBlock(s.active,9,5,8,BlockType::WaterFalling));m=buildFluidSurface(s,{0,0,0});top=-100;for(auto v:m.vertices)top=std::max(top,v.y);assert(std::abs(top-5.5f)<1e-5);
 assert(setBlock(s.active,8,5,8,BlockType::Air)&&setBlock(s.active,9,5,8,BlockType::Air));
 for(int x:{15,16})for(int y:{15,16})assert(setBlock(s.active,x,y,8,BlockType::Water));
 auto seam=buildFluidSurface(s,{0,0,0});for(const auto& v:seam.vertices)assert((v.flags&7)!=0); // No internal +X strip below the shared covered surface.
 return 0;
}const bool registered=test_harness::add("water_mesh_source_flow_and_falling_heights_share_material_and_seams",run);}
