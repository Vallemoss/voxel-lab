// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_PLAYER_MOVEMENT_HPP
#define VOXEL_LAB_PLAYER_MOVEMENT_HPP

#include "PlayerBody.hpp"

constexpr double PlayerAxisStep = 0.25;
constexpr std::size_t PlayerMaxMoveSteps = 64;
constexpr std::size_t PlayerContactAdjustments = 8;
static_assert(PlayerAxisStep > 0.0 && PlayerMaxMoveSteps > 0 && PlayerContactAdjustments > 0);

enum class PlayerMoveStatus { Completed, InvalidInput, InvalidBody, InitialBlocked, QueryFailed, PrecisionFailure };
struct PlayerMoveResult {
    PlayerMoveStatus status = PlayerMoveStatus::InvalidInput;
    CollisionVector applied{};
    std::array<bool, 3> blocked{};
    std::array<bool, 3> unknown{}; // Per-axis missing-region contacts, distinct from solids.
    CollisionResult lastCollision{CollisionStatus::Clear, {}, BlockType::Air, 0};
    std::size_t queriedCells = 0;
};

// Transactional on errors; ordinary solid/unknown contact clips motion and permits sliding
PlayerMoveResult movePlayer(const World& world, PlayerBody& player, const CollisionVector& displacement,
                            std::size_t maxCells = CollisionDefaultCellLimit);
// Spawn/teleport validation: commit only when the complete body is known free
CollisionResult tryPlacePlayerAtEye(const World& world, PlayerBody& player, const CollisionVector& eye,
                                    std::size_t maxCells = CollisionDefaultCellLimit);

#endif