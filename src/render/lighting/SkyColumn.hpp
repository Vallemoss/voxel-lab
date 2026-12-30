// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/World.hpp"
#include <climits>

// A collidable crown is not an opaque roof.
constexpr bool blocksDaylight(BlockType type){
    return type!=BlockType::OakLeaves && isOpaqueFullCube(type);
}
constexpr bool hidesFace(BlockType owner, BlockType neighbor){
    return blocksDaylight(neighbor) ||
        (owner==BlockType::OakLeaves && neighbor==BlockType::OakLeaves);
}

enum class SkyExposure { Unknown, Covered, Direct };
constexpr SkyExposure skyExposure(int roof,int y){
    if(roof==INT_MAX)return SkyExposure::Unknown;
    return y>roof?SkyExposure::Direct:SkyExposure::Covered;
}

// Only a complete transparent column may use the open-world sentinel.
template<class Read>
int highestSkyBlock(int top,Read read){
    for(int y=top;y>=-256;--y){
        auto q=read(y);
        if(q.status!=BlockQueryStatus::Available||!isKnownBlock(q.type))return INT_MAX;
        if(blocksDaylight(q.type))return y;
    }
    return -257;
}
