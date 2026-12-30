// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "HorizonCache.hpp"
#include <algorithm>
#include <cmath>

// Distances to the first unavailable column in +X, -X, +Z and -Z.
struct FlightRange {
    int view = 0, prefetch = 0, retention = 0;
    std::array<float,4> ready{}, visible{};
    std::array<float,2> heading{};
    void reset(int radius) {
        view = viewRadiusBlocks(radius);
        prefetch = view;
        retention = view;
        ready.fill(float(view));
    }
    void exclude(HorizonKey key, double x, double z) {
        const double left=16.*key[0]-.5-x, bottom=16.*key[1]-.5-z;
        const double right=left+16, top=bottom+16;
        const double dx=std::max({0.,left,-right}), dz=std::max({0.,bottom,-top});
        const float bound=float(std::max(.25,std::sqrt(dx*dx+dz*dz)-2.));
        // A corner column can constrain more than one wedge.
        const bool intersects[]{right>=dz,-left>=dz,top>=dx,-bottom>=dx};
        for(int i=0;i<4;++i) if(intersects[i]) ready[i]=std::min(ready[i],bound);
    }
};
