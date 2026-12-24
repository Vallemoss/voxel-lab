// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_COLLISION_HPP
#define VOXEL_LAB_COLLISION_HPP

#include "world/Block.hpp"
#include "world/Coordinates.hpp"
#include <array>
#include <cstddef>

struct World;
using CollisionVector = std::array<double, 3>;

struct Aabb {
    CollisionVector min{};
    CollisionVector max{};
};

enum class BoxRelation { Separated, Overlapping, InvalidBox };
bool validAabb(const Aabb& box);
// Contact at a face, edge or corner is separated; only positive volume overlaps
BoxRelation relateBoxes(const Aabb& first, const Aabb& second);

constexpr std::size_t CollisionDefaultCellLimit = 256;
constexpr std::size_t CollisionHardCellLimit = 4096;
static_assert(CollisionDefaultCellLimit > 0 && CollisionDefaultCellLimit <= CollisionHardCellLimit,
              "Default collision budget must be positive and fit the hard limit");
enum class CollisionStatus { Clear, Solid, RegionMissing, InvalidBox, InvalidBudget, CoordinateOutOfRange, CellLimit, InvalidMotion };

struct CollisionResult {
    CollisionStatus status = CollisionStatus::InvalidBox;
    GridPosition block; // Witness only for Solid or RegionMissing; not a nearest-hit result
    BlockType type = BlockType::Air; // Meaningful as content only for Solid
    std::size_t queriedCells = 0;
};

// Global coordinates, no mutation/allocation; only Clear proves the entire box is known empty
CollisionResult queryWorldBox(const World& world, const Aabb& box,
                              std::size_t maxCells = CollisionDefaultCellLimit);

struct AxisSweepResult {
    CollisionResult collision;
    double distance = 0.0; // Signed travel; contact/missing cells can shorten it
};

// Only one axis moves: the union box is the actual swept volume, not an endpoint check
AxisSweepResult sweepWorldAxis(const World& world, const Aabb& box, int axis, double distance,
                               std::size_t maxCells = CollisionDefaultCellLimit);

#endif