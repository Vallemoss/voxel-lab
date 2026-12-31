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
// Preserve representative patches across generator revisions, independent of load order.
std::uint64_t terrainSignature(TerrainProfile profile,int x,int z){
    const auto settings=terrainPreset(profile,1337);
    std::uint64_t hash=14695981039346656037ull;
    for(int dz=-32;dz<=32;++dz)for(int dx=-32;dx<=32;++dx){
        const auto f=sampleGeologyFields(settings,x+dx,z+dz);
        for(int value:{f.height,geologyWaterHeight(f,f.height),f.fallKind,f.fallBase,
                       f.aquiferBottom,f.aquiferTop,f.sealY,f.bar,int(f.springVent),int(f.lake)})
            hash=(hash^std::uint32_t(value))*1099511628211ull;
    }
    return hash;
}

int frozenWater(){
    static_assert(unsigned(TerrainProfile::GeologyV9)==22);
    const auto v8=TerrainProfile::GeologyV8, v9=TerrainProfile::GeologyV9;
    assert(terrainSignature(v8,527,-289)==18134281043897522356ull);
    assert(terrainSignature(v9,527,-289)==1419006898811175135ull);
    assert(terrainSignature(v8,-396,18)==8590823362518266121ull);
    assert(terrainSignature(v9,-396,18)==13064224436308628785ull);
    assert(terrainSignature(v8,-468,-946)==214940060261913992ull);
    assert(terrainSignature(v9,-468,-946)==4336918587227978397ull);
    return 0;
}
const bool frozen=test_harness::add("watershed_profile_signatures",frozenWater);
void checkBanks(unsigned seed,int centerX,int centerZ,int bottom=0){
    World world;
    const auto settings=terrainPreset(TerrainProfile::GeologyV9,seed);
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
// Open a one-wide trench at the waterline of a generated seep. Reclose
// the first cell and wait for the solver to retract all downstream flow.
int wetlandEdit(){
    int measured=0;
    for(unsigned seed=0;seed<12;++seed){
        const drainage::Network net(seed);
        const auto settings=terrainPreset(TerrainProfile::GeologyV9,seed);
        bool done=false;
        for(int i=0;i<net.count && !done;++i){
            int z=net.streams[i].start-8,x=int(std::round(net.center(i,net.streams[i].start)));
            for(unsigned j=0;j<net.rotation;++j){int t=x;x=-z;z=t;}
            GeologyFields patch[32][32];
            int area=0;
            for(int u=0;u<32;++u)for(int v=0;v<32;++v){
                patch[u][v]=sampleGeologyFields(settings,x+u-16,z+v-16);
                area+=patch[u][v].seep;
            }
            if(!area)continue;
            for(int u=6;u<26 && !done;++u)for(int v=6;v<26;++v){
                if(!patch[u][v].seep)continue;
                int level=patch[u][v].waterY;
                for(auto [dx,dz]:std::array<std::array<int,2>,4>{{{1,0},{0,1},{-1,0},{0,-1}}}){
                    bool dry=true;
                    for(int k=1;k<=5;++k)for(int side=-1;side<=1;++side)
                        {
                            const auto& bank=patch[u+k*dx+side*dz][v+k*dz-side*dx];
                            dry &= bank.height>=level && bank.aquiferTop<level-1;
                        }
                    if(!dry)continue;
                    World world;
                    assert(ensureRegion(world,{0,0,0}));
                    for(int a=0;a<32;++a)for(int b=0;b<32;++b){
                        std::array<BlockType,6> cells;
                        assert(sampleTerrainRange(settings,x+a-16,z+b-16,level-3,cells));
                        for(int j=0;j<6;++j)if(cells[j]!=BlockType::Air)
                            assert(setBlock(world,a,j,b,cells[j]));
                    }
                    WaterSimulation sim;
                    sim.observe(world,8);
                    auto settle=[&]{
                        for(int k=0;k<48;++k)assert(!sim.advance(world,.25,4096).saturated);
                        assert(sim.queued()==0);
                    };
                    auto wet=[&]{
                        int count=0;
                        for(int k=1;k<=4;++k)count+=isWater(queryBlock(world,u+k*dx,3,v+k*dz).type);
                        return count;
                    };
                    settle();
                    assert(wet()==0);
                    for(int k=1;k<=4;++k){
                        assert(setBlock(world,u+k*dx,3,v+k*dz,BlockType::Air));
                        sim.notify({u+k*dx,3,v+k*dz});
                    }
                    settle();
                    assert(wet()==4);
                    assert(setBlock(world,u+dx,3,v+dz,BlockType::Stone));
                    sim.notify({u+dx,3,v+dz});
                    settle();
                    assert(wet()==0);
                    std::cout<<"seed "<<seed<<" seep area "<<area<<" cut 0 -> 4 -> 0"<<std::endl;
                    done=true;
                    ++measured;
                    break;
                }
                if(done)break;
            }
            if(done)break;
        }
    }
    assert(measured>=6);
    return 0;
}
const bool registeredWetland=test_harness::add("wetland_edit",wetlandEdit);
int run(){
    const auto profile=terrainPreset(TerrainProfile::GeologyV9,1337);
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
    checkBanks(1,497,834); // Roof over a perched outlet.
    checkBanks(3,553,880); // Contact between two source catchments.
    checkBanks(1,604,772); // Outer edge of a shallow seep.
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
            const auto center=sampleGeologyFields(terrainPreset(TerrainProfile::GeologyV9,seed),sx,sz);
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
    std::cout<<upper<<" upper windows, "<<windows<<" headwaters, "<<rapids<<" riffles and 11 fixed reaches passed"<<std::endl;
    return 0;
}
const bool registered=test_harness::add("cascade_banks",run);
}
