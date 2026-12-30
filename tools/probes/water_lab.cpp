// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "WaterLab.hpp"
int main(){
    std::cout<<"model,mirror,units_before,units_after,peak_changed,dirty_chunk_ticks,p95_us\n";
    for(bool finite:{false,true})for(bool mirror:{false,true}){
        World world;
        water_lab::run(world,finite,mirror,[](const auto&...){});
    }
}
