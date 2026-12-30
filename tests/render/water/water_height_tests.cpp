// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/water/FluidSurface.hpp"
#include "world/Fluid.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include <cassert>
#include <cmath>
namespace {
// Put the ceiling in the next chunk and compare both mesh paths at the seam.
void checkCeiling(BlockType fluid, BlockType ceiling, bool visible) {
    TerrainRegionSet source(TerrainSettings{1337,0,0});
    assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
    assert(setBlock(source.active,8,15,8,fluid));
    assert(setBlock(source.active,8,16,8,ceiling));
    auto nearMesh=buildFluidSurface(source,{0,0,0});
    auto farMesh=buildExactColumnMesh(source.settings,0,0,&source);
    assert(nearMesh.ready && farMesh.ready);
    const float surface=14.5f+float(fluidHeight(fluid,ceiling));
    auto check=[&](const auto& mesh){
        int tops=0;
        for(const auto& v:mesh.vertices){
            if((v.flags&7u)!=2 || ((v.flags>>3)&255u)!=14 || v.y>15.5f)continue;
            assert(std::abs(v.y-surface)<1e-5f);
            ++tops;
        }
        assert(tops==(visible?4:0));
    };
    check(nearMesh);
    check(farMesh);
}
int run(){
 checkCeiling(BlockType::Water,BlockType::Stone,true);
 for(unsigned i=1;i<=WaterSpreadDistance;++i)
     checkCeiling(flowingWater(i),BlockType::Stone,true);
 checkCeiling(BlockType::Water,BlockType::Water,false);
 checkCeiling(BlockType::WaterFalling,BlockType::Stone,false);
 checkCeiling(BlockType::Water,BlockType::Lava,true);
 checkCeiling(BlockType::WaterFalling,BlockType::Lava,false);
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
