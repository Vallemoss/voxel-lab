// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Collision.hpp"
#include "world/World.hpp"
#include <cmath>
#include <limits>

namespace {

// Block centers are integers and their faces are at center +/- 0.5
bool cellRange(const Aabb& box, GridPosition& first, GridPosition& last) {
    const double low = static_cast<double>(std::numeric_limits<int>::min());
    const double high = static_cast<double>(std::numeric_limits<int>::max());
    int lower[3] = {}, upper[3] = {};
    for (int axis = 0; axis < 3; ++axis) {
        if (box.min[axis] < low - 0.5 || box.max[axis] > high + 0.5) return false;
        const double minFloor = std::floor(box.min[axis]);
        const double maxFloor = std::floor(box.max[axis]);
        // Compare against the half-cell face instead of rounding a value + 0.5
        const double a = minFloor + (box.min[axis] >= minFloor + 0.5 ? 1.0 : 0.0);
        const double b = maxFloor + (box.max[axis] > maxFloor + 0.5 ? 1.0 : 0.0);
        if (a < low || a > high || b < low || b > high || a > b) return false;
        lower[axis] = static_cast<int>(a);
        upper[axis] = static_cast<int>(b);
    }
    first = {lower[0], lower[1], lower[2]};
    last = {upper[0], upper[1], upper[2]};
    return true;
}

bool fitsBudget(const GridPosition& first, const GridPosition& last, std::size_t budget) {
    const long long spans[3] = {static_cast<long long>(last.x) - first.x + 1,
        static_cast<long long>(last.y) - first.y + 1, static_cast<long long>(last.z) - first.z + 1};
    std::size_t count = 1;
    for (const long long span : spans) {
        // Division before multiplication bounds work without overflowing the cell-count product
        if (span <= 0 || static_cast<unsigned long long>(span) > budget / count) return false;
        count *= static_cast<std::size_t>(span);
    }
    return true;
}

} // namespace

bool validAabb(const Aabb& box) {
    for (int axis = 0; axis < 3; ++axis) {
        if (!std::isfinite(box.min[axis]) || !std::isfinite(box.max[axis])
            || box.min[axis] >= box.max[axis]) return false;
    }
    return true;
}

BoxRelation relateBoxes(const Aabb& first, const Aabb& second) {
    if (!validAabb(first) || !validAabb(second)) return BoxRelation::InvalidBox;
    for (int axis = 0; axis < 3; ++axis) {
        if (first.max[axis] <= second.min[axis] || second.max[axis] <= first.min[axis]) {
            return BoxRelation::Separated;
        }
    }
    return BoxRelation::Overlapping;
}

CollisionResult queryWorldBox(const World& world, const Aabb& box, std::size_t maxCells) {
    CollisionResult result;
    if (!validAabb(box)) return result;
    if (maxCells == 0 || maxCells > CollisionHardCellLimit) {
        result.status = CollisionStatus::InvalidBudget;
        return result;
    }
    GridPosition first, last;
    if (!cellRange(box, first, last)) {
        result.status = CollisionStatus::CoordinateOutOfRange;
        return result;
    }
    if (!fitsBudget(first, last, maxCells)) {
        result.status = CollisionStatus::CellLimit;
        return result;
    }

    bool missing = false;
    GridPosition firstMissing;
    // X varies first; a wider loop variable also handles the final int-domain cell
    for (long long y = first.y; y <= last.y; ++y) {
        for (long long z = first.z; z <= last.z; ++z) {
            for (long long x = first.x; x <= last.x; ++x) {
                const GridPosition cell{static_cast<int>(x), static_cast<int>(y), static_cast<int>(z)};
                const BlockQuery content = queryBlock(world, cell.x, cell.y, cell.z);
                ++result.queriedCells;
                if (content.status == BlockQueryStatus::RegionMissing) {
                    if (!missing) firstMissing = cell;
                    missing = true;
                } else if (isCollidableBlock(content.type)) {
                    result.status = CollisionStatus::Solid;
                    result.block = cell;
                    result.type = content.type;
                    return result;
                }
            }
        }
    }
    result.status = missing ? CollisionStatus::RegionMissing : CollisionStatus::Clear;
    if (missing) result.block = firstMissing;
    return result;
}

AxisSweepResult sweepWorldAxis(const World& world, const Aabb& box, int axis, double distance, std::size_t maxCells) {
    AxisSweepResult result;
    if (!validAabb(box)) return result;
    if (axis < 0 || axis > 2 || !std::isfinite(distance)) {
        result.collision.status = CollisionStatus::InvalidMotion;
        return result;
    }
    if (distance == 0.0) {
        result.collision = queryWorldBox(world, box, maxCells);
        return result;
    }
    if (maxCells == 0 || maxCells > CollisionHardCellLimit) {
        result.collision.status = CollisionStatus::InvalidBudget;
        return result;
    }
    Aabb swept = box;
    if (distance > 0.0) swept.max[axis] += distance;
    else swept.min[axis] += distance;
    if (!validAabb(swept)) {
        result.collision.status = CollisionStatus::InvalidMotion;
        return result;
    }
    GridPosition first, last;
    if (!cellRange(swept, first, last)) {
        result.collision.status = CollisionStatus::CoordinateOutOfRange;
        return result;
    }
    if (!fitsBudget(first, last, maxCells)) {
        result.collision.status = CollisionStatus::CellLimit;
        return result;
    }
    result.collision.status = CollisionStatus::Clear;
    double allowed = std::abs(distance);
    for (long long y = first.y; y <= last.y; ++y) {
        for (long long z = first.z; z <= last.z; ++z) {
            for (long long x = first.x; x <= last.x; ++x) {
                const GridPosition cell{static_cast<int>(x), static_cast<int>(y), static_cast<int>(z)};
                const auto content = queryBlock(world, cell.x, cell.y, cell.z);
                ++result.collision.queriedCells;
                if (content.status == BlockQueryStatus::Available && !isCollidableBlock(content.type)) continue;
                const int center[3] = {cell.x, cell.y, cell.z};
                const double blockMin = center[axis] - 0.5, blockMax = center[axis] + 0.5;
                const bool initialOverlap = blockMin < box.max[axis] && blockMax > box.min[axis];
                double gap = initialOverlap ? 0.0 : (distance > 0.0 ? blockMin - box.max[axis] : box.min[axis] - blockMax);
                if (gap < 0.0) gap = 0.0;
                const auto status = content.status == BlockQueryStatus::Available ? CollisionStatus::Solid : CollisionStatus::RegionMissing;
                const bool solidTie = gap == allowed && status == CollisionStatus::Solid
                    && result.collision.status != CollisionStatus::Solid;
                if (gap < allowed || solidTie || (gap == allowed && result.collision.status == CollisionStatus::Clear)) {
                    allowed = gap;
                    result.collision.status = status;
                    result.collision.block = cell;
                    result.collision.type = content.type;
                }
            }
        }
    }
    result.distance = distance > 0.0 ? allowed : -allowed;
    return result;
}
