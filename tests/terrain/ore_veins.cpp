// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/Terrain.hpp"
#include "terrain/Ore.hpp"
#include "render/materials/BlockMaterials.hpp"
#include <cassert>
#include <iostream>
namespace {
int run(){
    std::array<int,8> counts{};
    for(auto profile:{TerrainProfile::Geology,TerrainProfile::GeologyV2}){
        const auto settings=terrainPreset(profile,1337);
        for(int x=-32;x<32;++x)for(int z=-32;z<32;++z){
            std::array<BlockType,257> column{};
            assert(sampleTerrainRange(settings,x,z,-256,column));
            int height=0;
            assert(sampleTerrainHeight(settings,x,z,height));
            for(int i=0;i<257;++i){
                auto ore=column[i];
                if(!isOre(ore))continue;
                const auto id=unsigned(ore)-unsigned(BlockType::CoalOre);
                ++counts[id];
                const int y=i-256;
                assert(height-y>=9&&y>-254&&isOpaqueFullCube(ore)&&isRayTargetBlock(ore));
                assert(terrainLayer(settings,{x,y,z},height)==ore);
                for(unsigned face=0;face<6;++face)assert(blockFaceLayer(ore,face)==OreLayerBase+id);
                assert(embeddedOre(BlockType::Air,1337,x,y,z,height)==BlockType::Air);
                assert(embeddedOre(BlockType::Dirt,1337,x,y,z,height)==BlockType::Dirt);
            }
        }
    }
    for(auto n:counts){assert(n>0);std::cout<<n<<' ';}
    std::cout<<"ore blocks across two geology profiles\n";
    return 0;
}
const bool registered=test_harness::add("crystal_veins_only_replace_buried_stone",run);
}
