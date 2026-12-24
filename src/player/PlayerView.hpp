// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_PLAYER_VIEW_HPP
#define VOXEL_LAB_PLAYER_VIEW_HPP

#include "PlayerPhysics.hpp"

enum class PlayerViewStatus { Ready, InvalidBody, InvalidTiming, CurrentUnavailable };
enum class PlayerViewMode { Disabled, HistoryReset, HistoryMismatch, BlockedHistory, Interpolated };
struct PlayerView {
    PlayerViewStatus status = PlayerViewStatus::InvalidBody;
    PlayerViewMode mode = PlayerViewMode::HistoryReset;
    PlayerBody body; // Visual snapshot only; never replaces the physical body
    CollisionVector eye{}; // Global double origin shared by camera conversion, picking and edits
    double alpha = 1.0; // Applied weight of the current tick; fallback uses the current pose
    CollisionResult safety;
    std::size_t queriedCells = 0; // View validation only, separate from physics/ray work
};

// Read-only conservative envelope validation; unsafe history falls back to known-free current pose
PlayerView samplePlayerView(const World& world, const PlayerBody& player, const PlayerPhysicsState& physics,
    bool interpolate = true, std::size_t maxCells = CollisionDefaultCellLimit);
const char* playerViewModeName(PlayerViewMode mode);

#endif