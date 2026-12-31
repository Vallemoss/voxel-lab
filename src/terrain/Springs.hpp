// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include <array>
struct SpringSize {
    int weight, discharge, radius, damp;
    bool operator==(const SpringSize&) const = default;
};
struct SpringRules {
    std::array<SpringSize,3> sizes={{{1,1,3,2},{1,2,4,3},{1,3,6,4}}};
    int fallChance=55, grade=100;
    int height=9, width=2, ledge=2, plunge=4, shape=0;
    bool adaptive=false;
    int lakeChance=50;
    bool groundwater=true;
    bool catchments=false;
    int rechargePercent=100;
    bool joints=true, perched=true, seeps=true;
    int select(unsigned hash) const{
        int total=0;
        for(auto s:sizes)total+=s.weight;
        if(!total)return -1;
        int n=int(hash%unsigned(total));
        for(int i=0;i<3;++i)if((n-=sizes[i].weight)<0)return i;
        return -1;
    }
    bool operator==(const SpringRules&) const = default;
};
inline constexpr SpringRules DefaultSprings{};
inline constexpr SpringRules MountainSprings{.height=32};
inline constexpr SpringRules WatershedSprings{.height=32,.adaptive=true};
inline constexpr SpringRules BasinSprings{.height=32,.adaptive=true,.catchments=true};
inline constexpr const SpringRules* springRules(int version){
    return version==5?&BasinSprings:version==4?&WatershedSprings:version==3?&MountainSprings:version==2?&DefaultSprings:nullptr;
}
