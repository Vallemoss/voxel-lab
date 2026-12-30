// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "terrain/CoastalChart.hpp"
#include "terrain/GeologyFields.hpp"
#include <iostream>
int main(){
    int eligible=0;int kinds[5]{};
    int counts[3][3]{};
    for(unsigned seed=0;seed<100;++seed){
        drainage::Network net(seed);
        for(int i=0;i<net.count;++i){
            int z=net.streams[i].start;
            int x=int(std::round(net.center(i,z)));
            for(unsigned j=0;j<net.rotation;++j){int t=x;x=-z;z=t;}
            auto f=sampleGeologyFields(terrainPreset(TerrainProfile::GeologyV6,seed),x,z);
            if(f.springSize<0||f.height>=f.waterY)return 1;
            int dx=0,dz=-1;
            for(unsigned j=0;j<net.rotation;++j){int t=dx;dx=-dz;dz=t;}
            auto lip=sampleGeologyFields(terrainPreset(TerrainProfile::GeologyV6,seed),x+dx*6,z+dz*6);
            eligible+=lip.fallKind!=0;
            if(lip.drainageCandidate && lip.waterY<f.waterY)return 2;
            ++kinds[lip.fallKind];
            if(lip.fallKind){
                int previous=f.waterY;
                int curtains=0;
                auto s=terrainPreset(TerrainProfile::GeologyV6,seed);
                for(int up=0;up<=18;++up){
                    int u=x+up*dx,v=z+up*dz;
                    auto field=sampleGeologyFields(s,u,v);
                    std::array<BlockType,24> cells;
                    if(!sampleTerrainRange(s,u,v,f.waterY,cells))return 3;
                    for(int k=0;k<24;++k){
                        BlockType b;
                        if(!sampleTerrainBlock(s,{u,f.waterY+k,v},b)||cells[k]!=b)return 4;
                    }
                    const int index=field.waterY-f.waterY;
                    if(index<0||index>=24||!isWater(cells[index])){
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
                if(curtains!=(lip.fallKind==3?3:1))return 10;
            }
            ++counts[f.province][f.springSize];
        }
    }
    for(int i=1;i<=4;++i){
        std::cout<<"kind "<<i<<": "<<kinds[i]<<std::endl;
        if(!kinds[i])return 11;
    }
    std::cerr<<"selected falls "<<eligible<<std::endl;
    std::cout<<"province,small,medium,large\n";
    for(int i=0;i<3;++i)std::cout<<i<<','<<counts[i][0]<<','<<counts[i][1]<<','<<counts[i][2]<<'\n';
}
