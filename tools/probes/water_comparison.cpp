// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "world/WaterSimulation.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

namespace {
// One cell wide, sealed ends, a four-block drop at x=6. Cross a chunk seam.
constexpr int length=19, crest=5, drop=6, capacity=256, cutoff=80;
constexpr int floorY(int x){return x<drop?crest-1:0;}
using Slice=std::array<std::array<int,crest+1>,length>;

void require(bool condition){
    if(!condition)throw std::runtime_error("Water comparison invariant failed");
}

// Reference experiment only. No pressure, evaporation or lateral Z flow.
// A column falls one cell per tick before neighbouring levels equilibrate.
struct Finite {
    Slice volume{};
    int supplied=0, removed=0;
    void step(int tick){
        auto& inlet=volume[0][crest];
        if(tick<cutoff){supplied+=capacity-inlet;inlet=capacity;}
        if(tick==cutoff){removed=inlet;inlet=0;}
        const int start=tick>=cutoff?1:0;
        for(int x=start;x<length;++x){
            for(int y=floorY(x)+2;y<=crest;++y){
                int q=std::min(volume[x][y],capacity-volume[x][y-1]);
                volume[x][y]-=q;
                volume[x][y-1]+=q;
            }
        }
        // The old state determines both fluxes. At most half a cell can
        // leave or arrive in one horizontal step.
        Slice delta{};
        for(int x=start;x+1<length;++x){
            for(int y=1+std::max(floorY(x),floorY(x+1));y<=crest;++y){
                int q=(volume[x][y]-volume[x+1][y])/4;
                delta[x][y]-=q;
                delta[x+1][y]+=q;
            }
        }
        int total=0;
        for(int x=0;x<length;++x)for(int y=1;y<=crest;++y){
            int& q=volume[x][y];
            q+=delta[x][y];
            require(q>=0 && q<=capacity && (y>floorY(x) || q==0));
            total+=q;
        }
        require(total==supplied-removed);
    }
};

struct Report {
    int arrival=0, before=0, after=0;
    void record(int tick,int wet){
        if(wet && !arrival)arrival=tick+1;
        if(tick==cutoff-1)before=wet;
        after=wet;
    }
};

void compare(){
    World w;
    require(ensureRegion(w,{0,0,0}));
    auto write=[&](int x,int y,int z,BlockType b){require(setBlock(w,10+x,y,12+z,b));};
    for(int x=-1;x<=length;++x)for(int y=0;y<=crest;++y)for(int z=-1;z<=1;++z)
        if(x<0||x==length||z!=0||y<=floorY(x))write(x,y,z,BlockType::Stone);
    WaterSimulation levels;
    Finite finite;
    Report a,b;
    std::cout<<"tick,levels_wet_floor,finite_wet_floor,finite_units,finite_basin_units\n";
    for(int t=0;t<240;++t){
        if(t==0||t==cutoff){
            write(0,crest,0,t==0?BlockType::Water:BlockType::Stone);
            levels.notify({10,crest,12});
        }
        auto step=levels.advance(w,WaterTickSeconds,4096);
        require(!step.saturated);
        finite.step(t);
        int wetA=0,wetB=0,basin=0;
        for(int x=drop;x<length;++x){
            wetA+=isWater(getBlock(w,10+x,1,12));
            wetB+=finite.volume[x][1]>0;
            for(int y=1;y<=crest;++y)basin+=finite.volume[x][y];
        }
        a.record(t,wetA);
        b.record(t,wetB);
        std::cout<<t+1<<','<<wetA<<','<<wetB<<','<<finite.supplied-finite.removed<<','<<basin<<'\n';
    }
    require(a.arrival>0 && b.arrival>0 && a.before && b.before && !a.after && b.after);
}
}
int main(){compare();}
