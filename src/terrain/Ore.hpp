// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Block.hpp"

// Stable, tilted veins in a jittered 8-block lattice. Unsigned arithmetic
// keeps the same distribution on both sides of the world origin.
constexpr BlockType embeddedOre(BlockType host,std::uint32_t seed,int x,int y,int z,int height){
    if(host!=BlockType::Stone||y<=-254||std::int64_t(height)-y<9)return host;
    const auto u=std::uint32_t(x),v=std::uint32_t(y),w=std::uint32_t(z);
    auto hash=seed^((u>>3)*0x8da6b343u)^((v>>3)*0xd8163841u)^((w>>3)*0xcb1ab31fu);
    hash^=hash>>16;
    hash*=0x7feb352du;
    hash^=hash>>15;
    hash*=0x846ca68bu;
    hash^=hash>>16;
    if((hash&3u)==0)return host;
    int dx=int(u&7)-3-int((hash>>2)&1);
    int dy=int(v&7)-2-int((hash>>3)&3);
    int dz=int(w&7)-3-int((hash>>5)&1);
    const int along=(hash&64)?dx:dz;
    const int across=(hash&64)?dz:dx;
    const int slope=dy*2+((hash&128)?along:-along);
    if(along*along+5*across*across+2*slope*slope>10)return host;

    // Select the species once per vein. Deep bands unlock rare crystals.
    const int band=y-int(v&7);
    const unsigned roll=(hash>>8)%100;
    if(band<=-120&&roll<4)return BlockType::PlatinumOre;
    if(band<=-88&&roll<9)return BlockType::DiamondOre;
    if(band<=-48&&roll<15)return BlockType::EmeraldOre;
    if(band<=-16&&roll<24)return BlockType::GoldOre;
    if(band<=16&&roll<35)return BlockType::SilverOre;
    if(roll<55)return BlockType::IronOre;
    if(roll<76)return BlockType::CopperOre;
    return BlockType::CoalOre;
}
