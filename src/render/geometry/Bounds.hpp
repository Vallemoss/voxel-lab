// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_BOUNDS_HPP
#define VOXEL_LAB_BOUNDS_HPP

#include <array>

using BoundsPoint = std::array<double,3>;
struct Bounds3 {
    BoundsPoint min{};
    BoundsPoint max{};
    bool present = false; // Empty geometry is distinct from a point or a flat surface
};

// Rendering bounds include their boundary and may have zero extent on an axis
bool validBounds(const Bounds3& bounds);
bool containsPoint(const Bounds3& bounds,const BoundsPoint& point);
// Invalid input leaves the destination unchanged
bool includePoint(Bounds3& bounds,const BoundsPoint& point);
bool translateBounds(const Bounds3& bounds,const BoundsPoint& offset,Bounds3& result);

#endif
