// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_PLAYER_PHYSICS_HPP
#define VOXEL_LAB_PLAYER_PHYSICS_HPP

#include "PlayerMovement.hpp"

constexpr double PlayerWalkSpeed = 6.0;
constexpr double PlayerSprintSpeed = 10.0;
constexpr double PlayerFlightSpeed = 10.0;
constexpr double PlayerGravity = 20.0; // Downward acceleration, world units/s^2
constexpr double PlayerJumpSpeed = 7.0; // Initial upward velocity, world units/s
constexpr double PlayerFallSpeedLimit = 30.0;
constexpr double PlayerGroundProbe = 0.001; // Maximum downward snap; never erases overlap
constexpr double PlayerPhysicsTick = 1.0 / 120.0;
constexpr std::size_t PlayerPhysicsMaxTicks = 12;
constexpr double PlayerPhysicsMaxFrame = PlayerPhysicsTick * PlayerPhysicsMaxTicks;
static_assert(PlayerWalkSpeed > 0.0 && PlayerGravity > 0.0 && PlayerJumpSpeed > 0.0
    && PlayerFallSpeedLimit > 0.0 && PlayerGroundProbe > 0.0
    && PlayerPhysicsTick > 0.0 && PlayerPhysicsMaxTicks > 0);

enum class GroundSupport { None, Solid, Unknown };
struct PlayerTickHistory {
    PlayerBody previous;
    PlayerBody current;
    bool valid = false;
};
struct SwimInput {
    bool toggle = false;
    double pitchRadians = 0;
    int forward = 0;
};
struct PlayerPhysicsState {
    bool fastSwim = false, compactPose = false;
    double standingHeight = 0, standingEye = 0;
    double verticalVelocity = 0.0;
    double accumulator = 0.0;
    bool grounded = false;
    bool swimming = false;
    bool flying = false;
    bool jumpPending = false; // A press can wait for the next tick, not for landing
    GroundSupport support = GroundSupport::None;
    PlayerTickHistory history; // Two adjacent confirmed ticks, not two rendered frames
};

enum class PlayerPhysicsStatus { Completed, InvalidInput, MovementFailed, SupportFailed };
struct PlayerPhysicsResult {
    PlayerPhysicsStatus status = PlayerPhysicsStatus::InvalidInput;
    PlayerMoveResult motion; // Frame totals; lastCollision remains the latest stored witness
    std::size_t ticks = 0;
    bool jumped = false;
    double discardedSeconds = 0.0; // Explicit overload policy, separate from measured frame time
};

// Finite horizontal velocity with Y=0; body/state commit together only on success
PlayerPhysicsResult advancePlayerPhysics(const World& world, PlayerBody& player, PlayerPhysicsState& state,
    const CollisionVector& horizontalVelocity, bool jumpPressed, double frameSeconds,
    std::size_t maxCells = CollisionDefaultCellLimit,bool swimUp=false, SwimInput swim={});
// Pause/resume drops partial time and queued presses, preserving vertical momentum
void pausePlayerPhysics(PlayerPhysicsState& state);
// Flight retains collision and clears momentum when toggled.
void setPlayerFlying(PlayerPhysicsState& state, bool enabled);
// A reset, resume, mode switch or external world change must not reuse an old visual path
void invalidatePlayerHistory(PlayerPhysicsState& state);

#endif
