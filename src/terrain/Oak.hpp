// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Block.hpp"
#include <algorithm>
#include <cstdlib>

// A jittered root stays at least two cells inside its eight-block plot.
struct OakColumn {
    int root=0, trunk=0, dx=0, dz=0;
    unsigned noise=0;
    bool operator==(const OakColumn&) const = default;
    BlockType at(int y) const {
        if(!trunk || y<=root || y>root+trunk+2)return BlockType::Air;
        const int level=y-root-trunk;
        const int radius=dx*dx+dz*dz;
        if(!radius && level<=0)return BlockType::OakLog;
        if(level< -2 || radius>(level==2?2:level==-2?4:6))return BlockType::Air;
        if(radius>=4 && ((noise>>((level+2)*3))&7)<2)return BlockType::Air;
        return BlockType::OakLeaves;
    }
};

template<class Ground>
OakColumn sampleOak(unsigned seed,int x,int z,Ground ground){
    const int cx=x-((x%8+8)%8), cz=z-((z%8+8)%8);
    unsigned h=seed ^ unsigned(cx)*0x85ebca6bu ^ unsigned(cz)*0x9e3779b9u;
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16;
    int rx=cx+2+int(h&3),rz=cz+2+int((h>>2)&3);
    const int dx=x-rx,dz=z-rz;
    if(dx*dx+dz*dz>6)return {};
    int height=0;
    if(!ground(rx,rz,(h>>8)%100,height) || height>248)return {};
    return {height,4+int((h>>4)%3),dx,dz,h^(unsigned(x)*73428767u)^(unsigned(z)*912931u)};
}
