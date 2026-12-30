// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/recipe/Sampler.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <fstream>

int main(int argc,char** argv){
    studio::Recipe r;
    if(argc!=3||!studio::load(argv[1],r))return 1;
    std::ofstream map(argv[2]);
    if(!map)return 2;
    map<<"version,seed,x,z,surface,water,zone,slope\n";
    std::cout<<"version,seed,wet,jumps5,wet_drops,max_step,plains,valley,ridge,us_per_column\n";
    for(int version:{2,3})for(unsigned seed:{1337u,42u,7351u,9001u}){
        r.seed=seed;
        r.schema=version;
        int wet=0,steep=0,drop=0,peak=0,count=0,zones[3]{};
        double time=0;
        for(int z=-1001;z<=1024;z+=31){
            auto prev=studio::column(r,-1025,z);
            for(int x=-1024;x<=1024;++x){
                const auto start=std::chrono::steady_clock::now();
                auto c=studio::column(r,x,z);
                time+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
                const int slope=std::abs(prev.height-c.height);
                assert(c.water>=c.height && c.zone>=0 && c.zone<=2);
                ++zones[c.zone];
                steep+=slope>=5;
                peak=std::max(peak,slope);
                wet+=c.water>c.height;
                drop+=(c.water>c.height && c.water>prev.water+1)||
                      (prev.water>prev.height && prev.water>c.water+1);
                if(x%8==0||z==363)
                    map<<version<<','<<seed<<','<<x<<','<<z<<','<<c.height<<','<<c.water<<','<<c.zone<<','<<slope<<'\n';
                ++count;
                prev=c;
            }
        }
        std::cout<<version<<','<<seed<<','<<wet<<','<<steep<<','<<drop<<','<<peak<<','
                 <<zones[0]<<','<<zones[1]<<','<<zones[2]<<','<<time/count<<'\n';
    }
    return map?0:3;
}
