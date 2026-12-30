// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Bounds.hpp"
#include <algorithm>
#include <cmath>

bool validBounds(const Bounds3& bounds) {
    if (!bounds.present) return false;
    for (int axis=0;axis<3;++axis)
        if (!std::isfinite(bounds.min[axis]) || !std::isfinite(bounds.max[axis])
            || bounds.min[axis]>bounds.max[axis]) return false;
    return true;
}

bool containsPoint(const Bounds3& bounds,const BoundsPoint& point) {
    if (!validBounds(bounds)) return false;
    for (int axis=0;axis<3;++axis)
        if (!std::isfinite(point[axis]) || point[axis]<bounds.min[axis] || point[axis]>bounds.max[axis]) return false;
    return true;
}

bool includePoint(Bounds3& bounds,const BoundsPoint& point) {
    for (double value:point) if (!std::isfinite(value)) return false;
    if (bounds.present && !validBounds(bounds)) return false;
    Bounds3 candidate=bounds;
    if (!candidate.present) candidate={point,point,true};
    else for (int axis=0;axis<3;++axis) {
        candidate.min[axis]=std::min(candidate.min[axis],point[axis]);
        candidate.max[axis]=std::max(candidate.max[axis],point[axis]);
    }
    bounds=candidate;
    return true;
}

bool translateBounds(const Bounds3& bounds,const BoundsPoint& offset,Bounds3& result) {
    if (!validBounds(bounds)) return false;
    Bounds3 candidate=bounds;
    for (int axis=0;axis<3;++axis) {
        if (!std::isfinite(offset[axis])) return false;
        candidate.min[axis]+=offset[axis];
        candidate.max[axis]+=offset[axis];
    }
    if (!validBounds(candidate)) return false;
    result=candidate;
    return true;
}
