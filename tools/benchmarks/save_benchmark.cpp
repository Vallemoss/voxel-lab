// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include <chrono>
#include <iostream>
int main(int argc,char** argv) {
    if(argc==2){
        WorldSave s;
        if(!readWorldSave(argv[1],s))return 2;
        std::cout<<"profile="<<terrainName(s.settings.profile)<<" seed="<<s.settings.seed
                 <<" edits="<<s.edits.size()<<" bytes="<<encodeWorldSave(s).size()<<'\n';
        return 0;
    }
    if(argc!=1)return 2;
    using Clock=std::chrono::steady_clock;
    std::cout<<"edits,bytes,encode_ms,decode_ms\n";
    for(int count:{0,1024,65536}) {
        WorldSave s;s.settings=terrainPreset(TerrainProfile::Hollows,1337);
        for(int i=0;i<count;++i)s.edits.push_back({{i,0,0},BlockType::Air});
        for(int repeat=0;repeat<10;++repeat) {
            auto start=Clock::now();auto bytes=encodeWorldSave(s);auto middle=Clock::now();
            WorldSave decoded;const bool valid=decodeWorldSave(bytes,decoded);auto end=Clock::now();
            if(!valid || encodeWorldSave(decoded)!=bytes)return 1;
            if(repeat)std::cout<<count<<','<<bytes.size()<<','
                <<std::chrono::duration<double,std::milli>(middle-start).count()<<','
                <<std::chrono::duration<double,std::milli>(end-middle).count()<<'\n';
        }
    }
}
