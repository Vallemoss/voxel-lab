// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace drainage {
constexpr int span=4096, half=span/2;
constexpr int seaReach=1300;
constexpr int level(int z){return std::max(0,seaReach-z)/68;}

// Keep every confluence on one datum. Group the original three unit drops
// into a short riffle separated by longer reaches of quiet water.
constexpr int cascadeLevel(int z){
    const int run=std::max(0,seaReach-z);
    const int tail=run%204;
    return (run/204)*3+(tail>=196)+(tail>=200);
}

struct Channel {
    int start, end, parent;
    double extent, phase, width;
};
struct Network {
    std::array<Channel,17> streams{};
    int count=0;
    unsigned rotation=0;

    explicit Network(std::uint32_t seed, int tileX=0, int tileZ=0) {
        auto h=seed ^ (unsigned(tileX)*0x9e3779b9u) ^ (unsigned(tileZ)*0x632be5abu);
        auto roll=[&](unsigned limit){
            h+=0x9e3779b9u;
            auto v=h;
            v=(v^(v>>16))*0x7feb352du;
            v=(v^(v>>15))*0x846ca68bu;
            return int((v^(v>>16))%limit);
        };
        rotation=roll(4);
        streams[count++]={-1180+roll(120),1910,-1,0.,roll(628)*.01,13.};
        for(int i=0;i<8;++i){
            int sign=i%2?1:-1;
            int end=-495+i*242+roll(82);
            int start=end-420-roll(95);
            int branch=count;
            streams[count++]={start,end,0,sign*(365.+roll(115)),roll(628)*.01,6.};
            if(roll(4)){
                int fork=end-155-roll(50);
                streams[count++]={fork-180-roll(44),fork,branch,sign*(114.+roll(54)),roll(628)*.01,3.5};
            }
        }
    }

    // All branches advance in the same local downstream coordinate. The
    // squared envelope brings both position and heading into the parent.
    double center(int id,double z) const {
        const auto& c=streams[id];
        if(c.parent<0)
            return 95.*std::sin(.004*z+c.phase)+28.*std::sin(.014*z+2*c.phase)
                  +6.*std::sin(.038*z+c.phase);
        double t=(c.end-z)/(c.end-c.start);
        double bend=1.+.16*std::sin(t*7+c.phase)+.05*std::sin(t*16+c.phase);
        return center(c.parent,z)+c.extent*t*t*(2.-t)*bend;
    }
    double radius(int id,double z) const {
        const auto& c=streams[id];
        double t=std::clamp((z-c.start)/(c.end-c.start),0.,1.);
        return 1.6+(c.width-1.6)*std::sqrt(t)*(1.+.12*std::sin(.024*z+c.phase));
    }
};
}
