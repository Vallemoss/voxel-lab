// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/World.hpp"
#include <climits>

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
        if(isOpaqueFullCube(q.type))return y;
    }
    return -257;
}
