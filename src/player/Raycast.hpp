// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_RAYCAST_HPP
#define VOXEL_LAB_RAYCAST_HPP

#include "world/Coordinates.hpp"
#include "world/Block.hpp"
#include <array>
#include <cstddef>
#include <string>

struct World;
using RayVector = std::array<double, 3>;
constexpr double BlockSelectionReach = 6.0;
constexpr std::size_t RaycastHardCellLimit = 4096;

enum class RaycastStatus { Hit, NoHit, RegionMissing, CoordinateOutOfRange, InvalidRay, TraversalLimit };

struct RaycastResult {
    RaycastStatus status = RaycastStatus::InvalidRay;
    GridPosition block;
    GridPosition normal;
    BlockType type = BlockType::Air;
    double distance = 0.0;
    std::size_t visitedCells = 0;
    bool startedInBlock = false;
};

// Read-only full-cube traversal; direction is normalized and reach includes its endpoint
RaycastResult castBlockRay(const World& world, const RayVector& origin, const RayVector& direction,
                          double maxDistance, std::size_t maxCells = 128);
std::string formatRaycastResult(const RaycastResult& result);

#endif