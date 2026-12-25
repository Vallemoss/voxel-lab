// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Climate.hpp"
#include <cstdint>
#include <utility>
namespace {
std::uint32_t corner(std::uint32_t seed,std::int64_t x,std::int64_t z){
    auto v=seed ^ std::uint32_t(x)*0x9e3779b9u ^ std::uint32_t(z)*0x85ebca6bu;
    v^=v>>16;v*=0x7feb352du;v^=v>>15;return (v>>16)&255u;
}
int field(std::uint32_t seed,int x,int z){
    constexpr std::int64_t size=64,scale=size*size*size;
    auto split=[](int a){std::int64_t cell=std::int64_t(a)/64,local=std::int64_t(a)%64;
        if(local<0){--cell;local+=64;}return std::pair{cell,local};};
    auto [cx,lx]=split(x);auto [cz,lz]=split(z);
    auto weight=[](std::int64_t t){return t*t*(192-2*t);};
    auto u=weight(lx),v=weight(lz);
    auto row=[&](int dz){return corner(seed,cx,cz+dz)*(scale-u)+corner(seed,cx+1,cz+dz)*u;};
    return int((row(0)*(scale-v)+row(1)*v)/(scale*scale));
}
}
Climate sampleClimate(std::uint32_t seed,int x,int z){
    int moisture=field(seed^0xa8541u,x,z),temp=field(seed^0x71b943u,x,z);
    return {moisture,temp,temp<100?Biome::Highlands:moisture<112?Biome::Drylands:Biome::Meadow};
}
