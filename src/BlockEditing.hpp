// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_BLOCK_EDITING_HPP
#define VOXEL_LAB_BLOCK_EDITING_HPP

#include "Raycast.hpp"
#include "PlayerBody.hpp"

struct PlayerPhysicsState;

enum class EditAction { None, Break, Place };
enum class EditStatus {
    NoAction, Applied, NoTarget, RegionMissing, InvalidRay, TraversalLimit,
    CoordinateOutOfRange, InitialCellSolid, InvalidFace, Occupied,
    CameraOverlap, PlayerOverlap, ViewOverlap, InvalidPlayerView, InvalidPlayerBody, InvalidMaterial, InvalidAction, WriteRejected, AllocationFailed
};

struct EditResult {
    EditAction action = EditAction::None;
    EditStatus status = EditStatus::NoAction;
    RaycastResult selection;
    GridPosition position;
    BlockType before = BlockType::Air;
    BlockType after = BlockType::Air;
};

// A unit face normal and checked integer addition; failure leaves result unchanged
bool adjacentBlockPosition(const GridPosition& block, const GridPosition& normal, GridPosition& result);
// Query a fresh ray and mutate only through World; never allocate a region or touch graphics
EditResult applyBlockEdit(World& world, EditAction action, const RayVector& origin, const RayVector& direction,
                         BlockType material = BlockType::Grass, double reach = BlockSelectionReach,
                         std::size_t maxCells = 128);
// Runtime entry point: ray origin is derived from this body, and placement protects its full box
EditResult applyPlayerBlockEdit(World& world, const PlayerBody& player, EditAction action, const RayVector& direction,
                               BlockType material = BlockType::Grass, double reach = BlockSelectionReach,
                               std::size_t maxCells = 128);
// Runtime visual-eye ray, with independent protection for physical and displayed body volumes
EditResult applyPlayerViewEdit(World& world, const PlayerBody& player, const PlayerPhysicsState& physics,
    bool interpolate, EditAction action, const RayVector& direction, BlockType material = BlockType::Grass,
    double reach = BlockSelectionReach, std::size_t maxCells = 128);
std::string formatEditResult(const EditResult& result);

#endif