// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "LightVolume.hpp"
#include "SkyColumn.hpp"
#include <algorithm>
#include <span>

struct SkySection {
    ChunkKey key{};
    std::vector<std::uint8_t> levels;
    unsigned at(int index)const{return levels[levels.size()==1?0:index];}
};

// Level 15 falls by one per face crossing. No source beyond this halo can
// contribute a positive level, including paths that turn around a corner.
template<class ReadColumn>
SkySection solveSkySection(ChunkKey key,ReadColumn column){
    constexpr int pad=14,n=16+2*pad;
    for(int k:key)if(k<(INT_MIN+pad)/16||k>(INT_MAX-15-pad)/16)return {};
    std::vector<std::uint8_t> grid(n*n*n,16);
    std::vector<int> queue;
    std::array<BlockType,n> cells{};
    const int bottom=key[1]*16-pad;
    for(int z=0;z<n;++z)for(int x=0;x<n;++x){
        const int roof=column(key[0]*16+x-pad,bottom,key[2]*16+z-pad,std::span<BlockType>(cells));
        if(roof==INT_MAX)continue;
        for(int y=0;y<n;++y){
            if(!isKnownBlock(cells[y])||isOpaqueFullCube(cells[y]))continue;
            const int i=x+n*(y+n*z);
            grid[i]=skyExposure(roof,bottom+y)==SkyExposure::Direct?15:0;
            if(grid[i])queue.push_back(i);
        }
    }
    for(std::size_t cursor=0;cursor<queue.size();++cursor){
        const int i=queue[cursor],x=i%n,y=i/n%n,z=i/(n*n);
        const int next=grid[i]-1;
        if(!next)continue;
        const auto visit=[&](int j){
            if(grid[j]<next){grid[j]=std::uint8_t(next);queue.push_back(j);}
        };
        if(x)visit(i-1);
        if(x<n-1)visit(i+1);
        if(y)visit(i-n);
        if(y<n-1)visit(i+n);
        if(z)visit(i-n*n);
        if(z<n-1)visit(i+n*n);
    }
    SkySection page{key,{}};
    for(int z=pad;z<pad+16;++z)for(int y=pad;y<pad+16;++y){
        auto first=grid.begin()+pad+n*(y+n*z);
        page.levels.insert(page.levels.end(),first,first+16);
    }
    if(std::all_of(page.levels.begin(),page.levels.end(),[&](auto v){return v==page.levels.front();}))
        page.levels=std::vector<std::uint8_t>(1,page.levels.front());
    return page;
}
