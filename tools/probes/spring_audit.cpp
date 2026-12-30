// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "terrain/CoastalChart.hpp"
#include "terrain/GeologyFields.hpp"
#include <iostream>
int main(){
    int eligible=0;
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
            ++counts[f.province][f.springSize];
        }
    }
    std::cerr<<"selected falls "<<eligible<<std::endl;
    std::cout<<"province,small,medium,large\n";
    for(int i=0;i<3;++i)std::cout<<i<<','<<counts[i][0]<<','<<counts[i][1]<<','<<counts[i][2]<<'\n';
}
