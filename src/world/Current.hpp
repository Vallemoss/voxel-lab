// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "World.hpp"
#include <algorithm>

// Estimate local flux from the live curtain, including edits and reloaded cells.
struct FallEnergy {
    int drop=0,width=1,depth=1;
    double force() const {
        return std::clamp(.12*drop+.14*width-.06*(depth-1),.12,1.8);
    }
};
template<class Read>
FallEnergy fallEnergy(Read read,int x,int y,int z){
    FallEnergy e;
    while(e.drop<24 && read(x,y+1+e.drop,z)==BlockType::WaterFalling)++e.drop;
    if(!e.drop)return e;
    for(auto d:std::array<std::array<int,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
        for(int r=1;r<=4;++r){
            if(read(x+r*d[0],y+1,z+r*d[1])!=BlockType::WaterFalling)break;
            ++e.width;
        }
    }
    while(e.depth<7 && read(x,y-e.depth,z)==BlockType::Water)++e.depth;
    return e;
}
