// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "render/horizon/HorizonMesh.hpp"
#include "render/horizon/CaveColumnCache.hpp"
#include <bit>
#include <iostream>
int main(){
    const auto terrain=terrainPreset(TerrainProfile::GeologyV9,1337);
    std::uint64_t baseline=0;
    std::cout<<"trial,cache,sampling_ms,overlay_ms,mesh_ms,columns,hits,vertices,signature"<<std::endl;
    for(int i=0;i<6;++i){
        bool cached=i%2;
        CaveColumnCache cache;
        ColumnTimings total;
        std::size_t samples=0,hits=0,vertices=0;
        std::uint64_t signature=14695981039346656037ull;
        auto add=[&](unsigned value){signature=(signature^value)*1099511628211ull;};
        for(auto z:{0,-19,-60,38})for(int x=-8;x<8;++x){
            ColumnTimings times;
            auto mesh=buildExactColumnMesh(terrain,x,z,nullptr,cached?&cache:nullptr,&times);
            if(!mesh.ready)return 1;
            total.sampleMs+=times.sampleMs;
            total.overlayMs+=times.overlayMs;
            total.meshMs+=times.meshMs;
            samples+=mesh.columnsSampled;
            hits+=mesh.generatedColumnCacheHits;
            vertices+=mesh.vertices.size();
            for(auto v:mesh.vertices){
                for(auto f:{v.x,v.y,v.z,v.u,v.v})add(std::bit_cast<unsigned>(f));
                add(v.flags);
            }
            for(auto index:mesh.indices)add(index);
        }
        if(i && baseline!=signature)return 2;
        baseline=signature;
        std::cout<<i<<','<<cached<<','<<total.sampleMs<<','<<total.overlayMs<<','<<total.meshMs
                 <<','<<samples<<','<<hits<<','<<vertices<<','<<signature<<std::endl;
    }
}
