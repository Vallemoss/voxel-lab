// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "terrain/CoastalChart.hpp"
#include "terrain/GeologyFields.hpp"
#include <chrono>
#include <iostream>
#include <string_view>
int inspectBanks(TerrainProfile profile, bool compare=true){
    const auto start=std::chrono::steady_clock::now();
    int checks=0, dips=0, sections=0, bars=0, aggraded=0;
    for(unsigned seed:{1337u,0u,1u,5u,42u,73u}){
        drainage::Network net(seed);
        auto settings=terrainPreset(profile,seed);
        for(int z=-850;z<=900;z+=10)for(int sign:{-1,1}){
            GeologyFields last;
            bool sampled=false;
            for(int d=0;d<=42;++d){
                int x=int(std::round(net.center(0,z)))+d*sign,v=z;
                for(unsigned j=0;j<net.rotation;++j){int t=x;x=-v;v=t;}
                const auto f=sampleGeologyFields(settings,x,v);
                if(compare && f.bar){
                    ++bars;
                    if(f.drainageCandidate && f.height>f.waterY-2)return 45;
                    auto old=sampleGeologyFields(terrainPreset(TerrainProfile::GeologyV8,seed),x,v);
                    if(f.height>old.height)++aggraded;
                    if(f.drainageCandidate!=old.drainageCandidate)return 46;
                }
                if(d && last.bankDistance>=0 && f.bankDistance<=10 &&
                   f.bankDistance>last.bankDistance && !last.sourceZone && !f.sourceZone &&
                   f.waterY==last.waterY && !f.ocean){
                    if(!sampled)++sections;
                    sampled=true;
                    ++checks;
                    dips+=f.height<last.height;
                }
                last=f;
            }
        }
    }
    const auto elapsed=std::chrono::steady_clock::now()-start;
    std::cout<<terrainName(profile)<<" "<<std::chrono::duration<double,std::milli>(elapsed).count()<<" ms ";
    std::cout<<"bank sections "<<sections<<" pairs "<<checks<<" dips "<<dips<<std::endl;
    if(compare && profile==TerrainProfile::GeologyV9){
        std::cout<<"bars "<<bars<<" raised beds "<<aggraded<<std::endl;
        if(!aggraded || !bars)return 47;
    }
    return checks<10000 || (profile>=TerrainProfile::GeologyV8 && dips*100>checks)?16:0;
}

int main(int argc,char** argv){
    if(argc==2 && std::string_view(argv[1])=="--timings"){
        // Keep validation samples outside the timed traversal.
        if(int result=inspectBanks(TerrainProfile::GeologyV8,false))return result;
        return inspectBanks(TerrainProfile::GeologyV9,false);
    }
    if(argc==2 && std::string_view(argv[1])=="--banks"){
        if(int result=inspectBanks(TerrainProfile::GeologyV7))return result;
        if(int result=inspectBanks(TerrainProfile::GeologyV8))return result;
        return inspectBanks(TerrainProfile::GeologyV9);
    }
    if(argc>2 || (argc==2 && std::string_view(argv[1])!="--legacy" && std::string_view(argv[1])!="--v7" && std::string_view(argv[1])!="--v8"))return 13;
    const auto profile=argc==1?TerrainProfile::GeologyV9:
        std::string_view(argv[1])=="--v8"?TerrainProfile::GeologyV8:
        std::string_view(argv[1])=="--legacy"?TerrainProfile::GeologyV6:TerrainProfile::GeologyV7;
    int lakes=0;
    int fractured=0,porous=0;
    int pools[3]{},surface[3]{};
    int changedShore=0, fitted=0;
    int hanging=0;
    int seeps=0;
    int perched=0;
    int branches=0;
    int rising=0;
    int rechargeChanges=0;
    int maxDrop=0;
    int eligible=0;int kinds[5]{};
    bool shown[5]{};
    int counts[3][3]{};
    for(unsigned index=0;index<=100;++index){
        unsigned seed=index==0?1337:index-1;
        drainage::Network net(seed);
        for(int i=0;i<net.count;++i){
            int z=net.streams[i].start;
            int x=int(std::round(net.center(i,z)));
            for(unsigned j=0;j<net.rotation;++j){int t=x;x=-z;z=t;}
            auto f=sampleGeologyFields(terrainPreset(profile,seed),x,z);
            if(profile==TerrainProfile::GeologyV9){
                const auto h=drainage::sample(seed,x,z,true,&BasinSprings).head;
                if(!h.nearby || h.recharge<0 || h.recharge>255 || h.basin.relief<0)return 26;
                rechargeChanges+=h.recharge!=drainage::sample(seed,x,z,true,&WatershedSprings).head.recharge;
            }
            if(f.springSize<0||f.height>=f.waterY)return 1;
            int dx=0,dz=-1;
            for(unsigned j=0;j<net.rotation;++j){int t=dx;dx=-dz;dz=t;}
            auto lip=sampleGeologyFields(terrainPreset(profile,seed),x+dx*6,z+dz*6);
            if(lip.fallKind && !shown[lip.fallKind]){
                std::cout<<"site "<<lip.fallKind<<" seed "<<seed<<" x "<<x+dx*6
                         <<" z "<<z+dz*6<<" base "<<f.waterY<<std::endl;
                shown[lip.fallKind]=true;
            }
            if(lip.fallKind && profile>=TerrainProfile::GeologyV7){
                auto support=drainage::sample(seed,x,z,true).head.support;
                if(support<24)return 14;
                auto vent=sampleGeologyFields(terrainPreset(profile,seed),x+dx*18,z+dz*18);
                if((!vent.springVent && !vent.lake) || vent.waterY>f.waterY+support)return 15;
                if(profile==TerrainProfile::GeologyV9 && !vent.lake){
                    auto settings=terrainPreset(profile,seed);
                    if(!vent.perched || vent.aquiferTop!=vent.waterY)return 33;
                    std::array<BlockType,3> shelf;
                    if(!sampleTerrainRange(settings,x+18*dx,z+18*dz,vent.waterY-2,shelf))return 34;
                    if(shelf[0]!=BlockType::MossyStone || !isWater(shelf[1]) || !isWater(shelf[2]))return 35;
                    perched+=index!=0;
                }
                if(vent.lake){
                    if(!index || !lakes)std::cout<<"lake seed "<<seed<<" x "<<x+35*dx<<" z "<<z+35*dz
                                            <<" y "<<vent.waterY<<std::endl;
                    lakes+=index!=0;
                    if(profile==TerrainProfile::GeologyV9 && index){
                        int changes=0;
                        auto settings=terrainPreset(profile,seed);
                        auto reference=terrainPreset(TerrainProfile::GeologyV8,seed);
                        for(int b=18;b<=56;++b)for(int offset=-22;offset<=22;++offset){
                            int u=x+b*dx+offset*dz,v=z+b*dz-offset*dx;
                            auto site=sampleGeologyFields(settings,u,v);
                            auto old=sampleGeologyFields(reference,u,v);
                            changes+=site.lake!=old.lake;
                            if(site.lake && site.waterY!=vent.waterY)return 39;
                        }
                        changedShore+=changes;
                        fitted+=changes!=0;
                    }
                    if(profile==TerrainProfile::GeologyV9){
                        // Trace a face-connected path through actual water cells,
                        // including the bend over the pass and the uphill feeder.
                        auto settings=terrainPreset(profile,seed);
                        bool seen[41][47]{};
                        std::vector<std::array<int,2>> route{{17,0}};
                        bool fed=false;
                        for(std::size_t j=0;j<route.size() && !fed;++j){
                            auto [b,k]=route[j];
                            if(b<17 || b>57 || std::abs(k)>23 || seen[b-17][k+23])continue;
                            seen[b-17][k+23]=true;
                            int u=x+b*dx+k*dz,v=z+b*dz-k*dx;
                            auto col=sampleGeologyFields(settings,u,v);
                            if(!col.drainageCandidate || col.waterY!=vent.waterY)continue;
                            BlockType cell;
                            if(!sampleTerrainBlock(settings,{u,vent.waterY,v},cell)||!isWater(cell))return 41;
                            if(b==56 && col.inlet)fed=true;
                            for(int step:{-1,1}){
                                route.push_back({b+step,k});
                                route.push_back({b,k+step});
                            }
                        }
                        if(!fed){std::cerr<<"disconnected inlet "<<seed<<" "<<i<<std::endl;return 42;}
                    }else for(int b=17;b<=35;++b){
                        BlockType water;
                        if(!sampleTerrainBlock(terrainPreset(profile,seed),{x+b*dx,vent.waterY,z+b*dz},water) ||
                           !isWater(water)){
                            auto cell=sampleGeologyFields(terrainPreset(profile,seed),x+b*dx,z+b*dz);
                            std::cerr<<"lake gap "<<seed<<" at "<<x+b*dx<<","<<z+b*dz<<" upstream "<<b<<" height "<<cell.height<<" target "<<vent.waterY<<" lake "<<cell.lake<<std::endl;
                            return 24;
                        }
                    }
                }
            }
            if(index<=1){
                if(!lip.fallKind && profile>=TerrainProfile::GeologyV8){
                    const int radius=WatershedSprings.sizes[f.springSize].radius+2*f.springSize;
                    std::cout<<"seed "<<seed<<" pool size "<<f.springSize<<" x "<<x+(radius+1)*dx
                             <<" z "<<z+(radius+1)*dz<<" y "<<f.waterY<<std::endl;
                }
                if(!index)continue;
            }
            if(lip.hanging){
                auto settings=terrainPreset(profile,seed);
                auto pool=sampleGeologyFields(settings,x+dx*3,z+dz*3);
                if(net.streams[i].parent<0 || pool.height>=f.waterY-BasinSprings.plunge)return 43;
                ++hanging;
            }
            eligible+=lip.fallKind!=0;
            if(lip.drainageCandidate && lip.waterY<f.waterY)return 2;
            ++kinds[lip.fallKind];
            if(lip.fallKind){
                int previous=f.waterY;
                int curtains=0;
                auto s=terrainPreset(profile,seed);
                for(int up=0;up<=18;++up){
                    int u=x+up*dx,v=z+up*dz;
                    auto field=sampleGeologyFields(s,u,v);
                    std::array<BlockType,52> cells;
                    if(!sampleTerrainRange(s,u,v,f.waterY,cells))return 3;
                    for(int k=0;k<52;++k){
                        BlockType b;
                        if(!sampleTerrainBlock(s,{u,f.waterY+k,v},b)||cells[k]!=b)return 4;
                    }
                    const int index=field.waterY-f.waterY;
                    if(index<0||index>=52||!isWater(cells[index])){
                        std::cerr<<"broken source "<<seed<<" "<<i<<" "<<up<<" "<<index<<std::endl;
                        return 5;
                    }
                    if(field.waterY<previous)return 8;
                    if(field.waterY>previous){
                        ++curtains;
                        for(int y=previous;y<=field.waterY;++y)
                            if(!isWater(cells[y-f.waterY]))return 6;
                    }
                    previous=field.waterY;
                    if(up==6 && lip.fallKind==4){
                        auto gap=sampleGeologyFields(s,u+dz,v-dx);
                        auto flank=sampleGeologyFields(s,u+2*dz,v-2*dx);
                        if(gap.fallBase!=-300||flank.fallBase==-300)return 9;
                    }
                    if(up==7 && (cells[2]==BlockType::Air)!=(lip.fallKind==1))return 7;
                }
                maxDrop=std::max(maxDrop,previous-f.waterY);
                if(curtains!=(lip.fallKind==3?3:1))return 10;
            }else{
                // Follow face-adjacent wet intervals uphill from the river.
                // No diagonal jumps or upward flow towards the outlet.
                const auto settings=terrainPreset(profile,seed);
                ++pools[f.springSize];
                for(int b=1;b<30;++b)for(int a=-12;a<=12;++a){
                    auto site=sampleGeologyFields(settings,x+b*dx+a*dz,z+b*dz-a*dx);
                    if(site.seep){
                        if(site.waterY-site.height!=1 || !site.drainageCandidate || !site.wetRock)return 37;
                        ++seeps;
                    }
                    surface[f.springSize]+=site.drainageCandidate && site.height<site.waterY;
                }
                if(profile==TerrainProfile::GeologyV9){
                    const int vent=2*(BasinSprings.sizes[f.springSize].radius+2*f.springSize)+3;
                    int highest=f.waterY-1;
                    for(int up=vent+2;up<=vent+21;++up)for(int side=-8;side<=8;++side){
                        int u=x+up*dx+side*dz,v=z+up*dz-side*dx;
                        auto col=sampleGeologyFields(settings,u,v);
                        if(col.branch){
                            if(!col.fractured || col.aquiferTop==-300)return 30;
                            BlockType water;
                            if(!sampleTerrainBlock(settings,{u,col.aquiferBottom,v},water)||!isWater(water))return 31;
                            ++branches;
                        }
                        if(col.aquiferTop==-300)continue;
                        if(col.aquiferTop>col.height-2 || col.aquiferTop<col.aquiferBottom)return 28;
                        highest=std::max(highest,col.aquiferTop);
                    }
                    rising+=highest>f.waterY;
                }
                bool reached=false;
                bool visited[17][32]{};
                std::vector<std::array<int,3>> open{{0,0,f.waterY}};
                for(std::size_t j=0;j<open.size()&&!reached;++j){
                    auto [a,b,head]=open[j];
                    if(a< -8||a>8||b<0||b>31||visited[a+8][b])continue;
                    int u=x+b*dx+a*dz,v=z+b*dz-a*dx;
                    auto site=sampleGeologyFields(settings,u,v);
                    if(site.waterY<head||site.waterY>head+1)continue;
                    BlockType water;
                    if(!sampleTerrainBlock(settings,{u,head,v},water)||!isWater(water))continue;
                    visited[a+8][b]=true;
                    reached=site.springVent;
                    if(reached && profile>=TerrainProfile::GeologyV8){
                        if(site.recharge!=lip.recharge || site.fractured!=lip.fractured)return 19;
                        if(site.aquiferTop!=site.waterY-1)return 21;
                        std::array<BlockType,3> seam;
                        if(!sampleTerrainRange(settings,u,v,site.waterY-3,seam))return 22;
                        for(auto cell:seam)if(!isWater(cell))return 23;
                        if(site.fractured)++fractured;else ++porous;
                    }
                    for(auto d:std::array<std::array<int,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})
                        open.push_back({a+d[0],b+d[1],site.waterY});
                }
                if(!reached){
                    std::cerr<<"no vent "<<seed<<" "<<i<<std::endl;
                    return 12;
                }
            }
            ++counts[f.province][f.springSize];
        }
    }
    if(profile==TerrainProfile::GeologyV9){
        std::cout<<"spring recharge changes "<<rechargeChanges<<std::endl;
        if(!rechargeChanges)return 27;
        std::cout<<"rising head "<<rising<<std::endl;
        if(!rising)return 29;
        std::cout<<"seam branch columns "<<branches<<std::endl;
        if(!branches)return 32;
        std::cout<<"perched springs "<<perched<<std::endl;
        if(!perched || perched+lakes!=eligible)return 36;
        std::cout<<"wetland seep columns "<<seeps<<std::endl;
        if(!seeps)return 38;
        std::cout<<"lake-fed contours "<<fitted<<" changed columns "<<changedShore<<std::endl;
        if(!changedShore)return 40;
        std::cout<<"hanging falls "<<hanging<<std::endl;
        if(!hanging)return 44;
    }
    if(profile>=TerrainProfile::GeologyV8){
        std::cout<<"lake-fed "<<lakes<<std::endl;
        if(!lakes || lakes>=eligible)return 25;
        std::cout<<"fractured "<<fractured<<" porous "<<porous<<std::endl;
        if(!fractured || !porous)return 20;
    }
    for(int i=0;i<3;++i){
        if(!pools[i])return 17;
        std::cout<<"size "<<i<<" pools "<<pools[i]<<" mean area "<<double(surface[i])/pools[i]<<std::endl;
        if(i && profile>=TerrainProfile::GeologyV8 && surface[i]*pools[i-1]<2*surface[i-1]*pools[i])return 18;
    }
    for(int i=1;i<=4;++i){
        std::cout<<"kind "<<i<<": "<<kinds[i]<<std::endl;
        if(!kinds[i])return 11;
    }
    std::cout<<"tallest "<<maxDrop<<std::endl;
    std::cout<<"selected falls "<<eligible<<std::endl;
    std::cout<<"province,small,medium,large\n";
    for(int i=0;i<3;++i)std::cout<<i<<','<<counts[i][0]<<','<<counts[i][1]<<','<<counts[i][2]<<'\n';
}
