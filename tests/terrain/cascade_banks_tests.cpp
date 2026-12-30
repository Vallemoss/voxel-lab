// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "terrain/Drainage.hpp"
#include <array>
#include "terrain/GeologyFields.hpp"
#include "world/WaterSimulation.hpp"
#include <cassert>
#include <iostream>

namespace {
void checkBanks(unsigned seed,int centerX,int centerZ,int bottom=0){
    World world;
    const auto settings=terrainPreset(TerrainProfile::GeologyV8,seed);
    for(int ry=0;ry<2;++ry)assert(ensureRegion(world,{0,ry,0}));
    bool dry[32][32]{};
    int count=0;
    for(int z=0;z<32;++z)for(int x=0;x<32;++x){
        const int wx=centerX+x-16,wz=centerZ+z-16;
        auto f=sampleGeologyFields(settings,wx,wz);
        dry[x][z]=!f.drainageCandidate;
        std::array<BlockType,64> column;
        assert(sampleTerrainRange(settings,wx,wz,bottom,column));
        for(int y=0;y<64;++y){
            count+=isWater(column[y]);
            if(column[y]!=BlockType::Air)assert(setBlock(world,x,y,z,column[y]));
        }
    }
    assert(count>0);
    WaterSimulation sim;
    sim.observe(world,16);
    int spills=0;
    for(int tick=0;tick<48;++tick){
        auto step=sim.advance(world,.25,4096);
        assert(!step.saturated);
        for(auto& change:step.changes){
            const auto p=change.position;
            if(dry[p.x][p.z] && isWater(change.after)){
                if(!spills)std::cout<<"spill in seed "<<seed<<" at "<<centerX+p.x-16<<","<<p.y+bottom<<","<<centerZ+p.z-16<<std::endl;
                ++spills;
            }
        }
    }
    assert(!spills && sim.queued()==0);
}
int run(){
    const auto profile=terrainPreset(TerrainProfile::GeologyV8,1337);
    for(auto site:{GridPosition{-468,0,-926},GridPosition{-428,0,-795}}){
        const auto f=sampleGeologyFields(profile,site.x,site.z);
        assert(f.sourceZone && f.fallKind==0);
    }
    // Cross all three steps in the reach reported at (-108,-321).
    int drops=0;
    for(int z=-336;z<=-321;++z){
        const int dz=drainage::cascadeLevel(z)-drainage::cascadeLevel(z+1);
        assert(dz==0 || dz==1);
        drops+=dz;
    }
    assert(drops==3);
    checkBanks(1337,-108,-321);
    // The last step reaches Y=0 before the actual shoreline.
    checkBanks(0,-113,-1100);
    checkBanks(1,9,1100);
    checkBanks(1337,-396,18);
    checkBanks(1337,-475,617);
    checkBanks(1337,527,-274);
    checkBanks(5,-506,-855);
    checkBanks(11,430,949); // A cave formerly punctured the porous seam.
    int windows=0,rapids=0,upper=0;
    for(unsigned seed=0;seed<12;++seed){
        const drainage::Network net(seed);
        auto checkRotated=[&](int x,int z){
            for(unsigned j=0;j<net.rotation;++j){
                const int t=x;
                x=-z;
                z=t;
            }
            checkBanks(seed,x,z);
        };
        for(int i=0;i<net.count;++i){
            const auto& reach=net.streams[i];
            checkRotated(int(std::round(net.center(i,reach.start))),reach.start-5);
            ++windows;
            // Include the buried seam, the upper spillway and the far shore.
            int sx=int(std::round(net.center(i,reach.start))),sz=reach.start-35;
            for(unsigned j=0;j<net.rotation;++j){int t=sx;sx=-sz;sz=t;}
            const auto center=sampleGeologyFields(terrainPreset(TerrainProfile::GeologyV8,seed),sx,sz);
            if(center.lake){
                for(int up:{22,36,49}){
                    int x=int(std::round(net.center(i,reach.start))),z=reach.start-up;
                    for(unsigned j=0;j<net.rotation;++j){int t=x;x=-z;z=t;}
                    checkBanks(seed,x,z,std::max(0,center.waterY-48));
                    ++upper;
                }
            }else{
                checkRotated(int(std::round(net.center(i,reach.start))),reach.start-20);
                ++upper;
            }
            if(seed>=8)continue;
            for(int z=drainage::seaReach-200;z>=reach.start;z-=204){
                if(z>reach.end)continue;
                checkRotated(int(std::round(net.center(i,z))),z);
                ++rapids;
            }
        }
    }
    assert(upper>windows);
    std::cout<<upper<<" upper windows, "<<windows<<" headwaters, "<<rapids<<" riffles and 8 fixed reaches passed"<<std::endl;
    return 0;
}
const bool registered=test_harness::add("cascade_banks",run);
}
