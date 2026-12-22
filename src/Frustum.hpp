// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_FRUSTUM_HPP
#define VOXEL_LAB_FRUSTUM_HPP

#include "Bounds.hpp"

// Column-major projection * view, using OpenGL's -w..w clip depth
using ClipMatrix = std::array<double, 16>;
struct FrustumPlane {
    BoundsPoint normal{};
    double offset = 0.0;
};
struct Frustum {
    std::array<FrustumPlane, 6> planes{};
    bool valid = false;
};

constexpr double FrustumBaseMargin = 0.0001;
Frustum extractFrustum(const ClipMatrix& clip);
// Conservative plane test: true means keep, not guaranteed pixel visibility
// Invalid data or uncertain arithmetic keeps the mesh instead of hiding it
bool mayIntersectFrustum(const Frustum& frustum, const Bounds3& bounds,
    double margin = FrustumBaseMargin);

#endif