// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "WaterLab.hpp"
int main(){
    std::cout<<"model,mirror,units_before,units_after,peak_changed,dirty_chunk_ticks,p95_us\n";
    for(bool finite:{false,true})for(bool mirror:{false,true}){
        World world;
        std::uint64_t trace=14695981039346656037ull;
        water_lab::run(world,finite,mirror,[&](const auto&,const auto&,const auto& cells,const auto&){
            for(auto amount:cells)trace=(trace^unsigned(amount))*1099511628211ull;
        });
        // Each orientation must reproduce all 240 pre-optimization grids.
        if(!finite)water_lab::check(trace==8180245925747928997ull);
    }
}
