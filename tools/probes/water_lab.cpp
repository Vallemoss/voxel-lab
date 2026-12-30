// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "world/WaterSimulation.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <set>
namespace {
constexpr int X=16,Y=6,Z=11;
using Grid=std::array<int,X*Y*Z>;
int key(int x,int y,int z){return (x*Y+y)*Z+z;}
void check(bool ok){if(!ok)throw std::runtime_error("Water lab invariant");}
bool wall(int x,int y,int z,int t){
    return !x||x==X-1||!z||z==Z-1||!y||
        (x<6 && (y<5||z!=5))||(x==5&&t<10)||
        (x==1&&t>=100)||(x>=8&&x<=11&&z>=4&&z<=6);
}
void run(bool finite,bool mirror){
    World world;
    for(int i:{0,1})check(ensureRegion(world,{i,0,0}));
    auto pos=[&](int x,int y,int z){return GridPosition{26+x,y,12+(mirror?Z-1-z:z)};};
    auto each=[&](auto fn){
        for(int x=0;x<X;++x)for(int y=0;y<Y;++y)for(int z=0;z<Z;++z)
            fn(x,y,z,key(x,y,z));
    };
    WaterSimulation sim;
    auto put=[&](GridPosition p,BlockType b){check(setBlock(world,p.x,p.y,p.z,b));};
    each([&](int x,int y,int z,int){if(wall(x,y,z,0))put(pos(x,y,z),BlockType::Stone);});
    Grid water{};
    int net=0,peak=0,uploads=0,total=0,atCut=0;
    std::vector<double> times;
    decltype(world.regions)::node_type saved;
    for(int t=0;t<240;++t){
        if(t==18)saved=world.regions.extract(RegionKey{1,0,0});
        if(t==26){world.regions.insert(std::move(saved));sim.notify(pos(6,1,5));}
        if(t==0||t==10||t==100){
            const auto p=pos(t==10?5:1,5,5);
            put(p,t==0?BlockType::Water:t==10?BlockType::Air:BlockType::Stone);
            sim.notify(p);
        }
        const Grid old=water;
        const auto start=std::chrono::steady_clock::now();
        const auto open=[&](int x,int y,int z){return (saved.empty()||x<6)&&!wall(x,y,z,t);};
        if(finite){
            auto& inlet=water[key(1,5,5)];
            if(t<=100){int target=t<100?256:0;net+=target-inlet;inlet=target;}
            each([&](int x,int y,int z,int i){
                if(water[i]&&open(x,y,z)&&open(x,y-1,z)){
                    int q=std::min(water[i],256-water[i-Z]);
                    water[i]-=q;water[i-Z]+=q;
                }
            });
            Grid delta{};
            each([&](int x,int y,int z,int i){
                if(!open(x,y,z))return;
                for(int axis:{0,1})if(open(x+axis,y,z+1-axis)){
                    int j=key(x+axis,y,z+1-axis),q=(water[i]-water[j])/8;
                    delta[i]-=q;delta[j]+=q;
                }
            });
            for(int i=0;i<X*Y*Z;++i)water[i]+=delta[i];
        }else{
            auto step=sim.advance(world,WaterTickSeconds,4096);
            check(!step.saturated);
            for(auto c:step.changes){
                auto p=c.position;
                water[key(p.x-26,p.y,mirror?Z-1-(p.z-12):p.z-12)]=32*waterStrength(c.after);
            }
            water[key(1,5,5)]=t<100?256:0;
        }
        times.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());
        std::set<std::pair<int,int>> dirty;
        total=0;int changed=0;
        each([&](int x,int y,int z,int i){
            check(water[i]>=0&&water[i]<=256);
            total+=water[i];
            if(old[i]!=water[i]){
                ++changed;
                auto p=pos(x,y,z);dirty.emplace(p.x/16,p.z/16);
            }
        });
        if(finite)check(total==net);
        peak=std::max(peak,changed);
        uploads+=int(dirty.size());
        if(t==99){atCut=total;check(water[key(6,1,5)]>0);}
    }
    std::sort(times.begin(),times.end());
    std::cout<<(finite?"finite":"levels")<<','<<mirror<<','<<atCut<<','<<total<<','<<peak<<','<<uploads<<','<<times[227]<<'\n';
}
}
int main(){
    std::cout<<"model,mirror,units_before,units_after,peak_changed,dirty_chunk_ticks,p95_us\n";
    for(bool finite:{false,true})for(bool mirror:{false,true})run(finite,mirror);
}
