// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Frustum.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
bool validPlane(const FrustumPlane& plane) {
    for (double value : plane.normal) if (!std::isfinite(value)) return false;
    const double length = std::hypot(plane.normal[0], plane.normal[1], plane.normal[2]);
    return std::isfinite(plane.offset) && std::isfinite(length) && std::abs(length - 1.0) < 0.000001;
}
} // namespace

Frustum extractFrustum(const ClipMatrix& clip) {
    for (double value : clip) if (!std::isfinite(value)) return {};
    Frustum result;
    for (int axis = 0; axis < 3; ++axis) {
        for (int side = 0; side < 2; ++side) {
            const double sign = side == 0 ? 1.0 : -1.0;
            auto& plane = result.planes[axis * 2 + side];
            // Row 3 +/- row axis; storage index is column * 4 + row
            for (int component = 0; component < 3; ++component)
                plane.normal[component] = clip[component * 4 + 3] + sign * clip[component * 4 + axis];
            plane.offset = clip[15] + sign * clip[12 + axis];
            const double length = std::hypot(plane.normal[0], plane.normal[1], plane.normal[2]);
            if (!std::isfinite(length) || length <= 0.0) return {};
            for (double& value : plane.normal) value /= length;
            plane.offset /= length;
            if (!validPlane(plane)) return {};
        }
    }
    result.valid = true;
    return result;
}

bool mayIntersectFrustum(const Frustum& frustum, const Bounds3& bounds, double margin) {
    if (!frustum.valid || !validBounds(bounds) || !std::isfinite(margin) || margin < 0.0) return true;
    for (const auto& plane : frustum.planes) if (!validPlane(plane)) return true;
    double magnitude = 1.0;
    for (int axis = 0; axis < 3; ++axis)
        magnitude = std::max({magnitude, std::abs(bounds.min[axis]), std::abs(bounds.max[axis])});
    bool outside = false;
    for (const auto& plane : frustum.planes) {
        // Greatest plane value over this box: choose the endpoint matching each normal sign
        double greatest = plane.offset;
        for (int axis = 0; axis < 3; ++axis)
            greatest += plane.normal[axis] * (plane.normal[axis] >= 0.0 ? bounds.max[axis] : bounds.min[axis]);
        // Extra slack for float drawing transforms; large coordinates reduce rejection precision
        const double padding = margin + 64.0 * std::numeric_limits<float>::epsilon()
            * (magnitude + std::abs(plane.offset));
        if (!std::isfinite(greatest) || !std::isfinite(padding)) return true;
        if (greatest < -padding) outside = true;
    }
    return !outside;
}