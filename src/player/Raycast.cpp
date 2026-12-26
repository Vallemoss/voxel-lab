// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Raycast.hpp"
#include "world/World.hpp"
#include "world/Torch.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

namespace {

bool finiteVector(const RayVector& vector) {
    return std::isfinite(vector[0]) && std::isfinite(vector[1]) && std::isfinite(vector[2]);
}

GridPosition gridPosition(const std::array<int, 3>& value) {
    return {value[0], value[1], value[2]};
}

} // namespace

RaycastResult castBlockRay(const World& world, const RayVector& origin, const RayVector& direction,
                          double maxDistance, std::size_t maxCells) {
    RaycastResult result;
    if (!finiteVector(origin) || !finiteVector(direction) || !std::isfinite(maxDistance)
        || maxDistance < 0.0 || maxCells == 0 || maxCells > RaycastHardCellLimit) return result;

    // Scale before normalization to handle very large or very small finite components
    const double scale = std::max({std::abs(direction[0]), std::abs(direction[1]), std::abs(direction[2])});
    if (scale == 0.0) return result;
    RayVector unit = {direction[0] / scale, direction[1] / scale, direction[2] / scale};
    const double length = std::hypot(unit[0], unit[1], unit[2]);
    for (double& component : unit) component /= length;

    std::array<int, 3> cell{}, step{};
    RayVector next{}, delta{};
    const double infinity = std::numeric_limits<double>::infinity();
    for (int axis = 0; axis < 3; ++axis) {
        const double shifted = origin[axis] + 0.5;
        double initial = std::floor(shifted);
        // At an exact boundary, start in the cell on the forward side of the ray
        if (unit[axis] < 0.0 && initial == shifted) initial -= 1.0;
        if (initial < std::numeric_limits<int>::min() || initial > std::numeric_limits<int>::max()) {
            result.status = RaycastStatus::CoordinateOutOfRange;
            return result;
        }
        cell[axis] = static_cast<int>(initial);
        step[axis] = unit[axis] > 0.0 ? 1 : (unit[axis] < 0.0 ? -1 : 0);
        if (step[axis] == 0) {
            next[axis] = delta[axis] = infinity;
        } else {
            const double plane = static_cast<double>(cell[axis]) + (step[axis] > 0 ? 0.5 : -0.5);
            next[axis] = (plane - origin[axis]) / unit[axis];
            delta[axis] = 1.0 / std::abs(unit[axis]);
        }
    }

    double distance = 0.0;
    GridPosition entryNormal;
    while (result.visitedCells < maxCells) {
        result.block = gridPosition(cell);
        result.normal = entryNormal;
        result.distance = distance;
        ++result.visitedCells;
        const BlockQuery query = queryBlock(world, cell[0], cell[1], cell[2]);
        if (query.status == BlockQueryStatus::RegionMissing) {
            result.status = RaycastStatus::RegionMissing;
            return result;
        }
        double shapeDistance=distance;
        GridPosition shapeNormal=entryNormal;
        const bool shapeHit=!isTorch(query.type)||intersectTorch(query.type,gridPosition(cell),origin,unit,distance,
            std::min({next[0],next[1],next[2],maxDistance}),shapeDistance,shapeNormal);
        if (isRayTargetBlock(query.type)&&shapeHit) {
            result.distance=shapeDistance;
            result.normal=shapeNormal;
            result.status = RaycastStatus::Hit;
            result.type = query.type;
            result.startedInBlock = result.visitedCells == 1 && shapeDistance==0;
            return result;
        }
        const double crossing = std::min({next[0], next[1], next[2]});
        if (crossing > maxDistance) {
            result.status = RaycastStatus::NoHit;
            result.distance = maxDistance;
            return result;
        }
        if (result.visitedCells == maxCells) {
            result.status = RaycastStatus::TraversalLimit;
            return result;
        }

        // Exact computed ties step together; choose one normal with X, Y, Z priority
        std::array<int, 3> normal{};
        bool choseNormal = false;
        for (int axis = 0; axis < 3; ++axis) {
            if (next[axis] != crossing) continue;
            if (!choseNormal) {normal[axis] = -step[axis];choseNormal = true;}
            const long long neighbor = static_cast<long long>(cell[axis]) + step[axis];
            if (neighbor < std::numeric_limits<int>::min() || neighbor > std::numeric_limits<int>::max()) {
                result.status = RaycastStatus::CoordinateOutOfRange;
                result.distance = crossing;
                return result;
            }
            cell[axis] = static_cast<int>(neighbor);
            next[axis] += delta[axis];
        }
        entryNormal = gridPosition(normal);
        distance = crossing;
    }
    return result;
}

std::string formatRaycastResult(const RaycastResult& result) {
    std::ostringstream text;
    text.imbue(std::locale::classic());
    if (result.status == RaycastStatus::Hit) {
        text << "target " << result.block.x << ',' << result.block.y << ',' << result.block.z
            << " @" << std::fixed << std::setprecision(2) << result.distance
            << " | face " << result.normal.x << ',' << result.normal.y << ',' << result.normal.z;
    } else {
        const char* state = "invalid";
        switch (result.status) {
            case RaycastStatus::NoHit: state = "none"; break;
            case RaycastStatus::RegionMissing: state = "unknown"; break;
            case RaycastStatus::CoordinateOutOfRange: state = "out of range"; break;
            case RaycastStatus::TraversalLimit: state = "cell limit"; break;
            default: break;
        }
        text << "target " << state;
    }
    text << " | cells " << result.visitedCells;
    return text.str();
}
