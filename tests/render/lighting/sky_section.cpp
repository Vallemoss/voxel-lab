// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/lighting/SkySection.hpp"
#include <cassert>
namespace {
int run(){
    for(int mode=0;mode<4;++mode){
        auto read=[=](GridPosition p){
            bool shaft=(p.x==2&&p.z==2&&p.y>=3);
            bool passage=p.y==3&&((p.x>=2&&p.z==2)||(mode==1&&p.x==6&&p.z>=2));
            bool air=mode==3||(mode!=2&&(shaft||passage||p.y>12));
            return BlockQuery{BlockQueryStatus::Available,air?BlockType::Air:BlockType::Stone};
        };
        auto sky=[&](int x,int z){return mode==3?-257:read({x,12,z}).type==BlockType::Air?2:12;};
        auto solve=[&](ChunkKey key){
            return solveSkySection(key,[&](int x,int y,int z,std::span<BlockType> cells){
                for(auto& c:cells)c=read({x,y++,z}).type;
                return sky(x,z);
            });
        };
        const auto page=solve({0,0,0});
        const auto ref=buildLightVolume({-8,-8,-8},read,sky);
        for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x){
            const GridPosition p{x,y,z};
            assert(page.at(x+16*(y+16*z))==(read(p).type==BlockType::Stone?16:ref.sample(p)[0]));
        }
        if(mode==3)assert(page.levels.size()==1);
        if(mode<2)assert(solve({1,0,0}).at(16*(3+16*2))==1);
    }
    return 0;
}
const bool registered=test_harness::add("skylight_section_matches_reference_at_bends_and_edges",run);
}
