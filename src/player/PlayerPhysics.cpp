// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "PlayerPhysics.hpp"
#include "WaterContact.hpp"
#include <algorithm>
#include <cmath>

namespace {

// Shrinking stays inside the old body. Expansion requires a fresh collision
// query, including when a swimmer leaves water under a low rock ledge.
void updateSwimPose(const World& world, PlayerBody& body, PlayerPhysicsState& state,
                    const WaterContact& water, std::size_t maxCells) {
    if(state.flying || water.fraction<=.10)state.fastSwim=false;
    if(state.fastSwim && !state.compactPose){
        state.standingHeight=body.height;
        state.standingEye=body.eyeHeight;
        const double height=std::min(body.height,.6);
        const double eye=std::min({body.eyeHeight,height*.75,.45});
        if(water.eyes)body.feet[1]+=std::min(body.height-height,body.eyeHeight-eye);
        body.height=height;
        body.eyeHeight=eye;
        state.compactPose=true;
    }else if(!state.fastSwim && state.compactPose){
        PlayerBody standing=body;
        standing.height=state.standingHeight;
        standing.eyeHeight=state.standingEye;
        const double drop=std::min(standing.eyeHeight-body.eyeHeight,standing.height-body.height);
        for(double offset:{drop,0.}){
            standing.feet[1]=body.feet[1]-offset;
            Aabb box;
            if(playerBounds(standing,box) && queryWorldBox(world,box,maxCells).status==CollisionStatus::Clear){
                body=standing;
                state.compactPose=false;
                break;
            }
        }
    }
}

void collectMotion(PlayerMoveResult& total, const PlayerMoveResult& part) {
    total.queriedCells += part.queriedCells;
    for (int axis = 0; axis < 3; ++axis) {
        total.applied[axis] += part.applied[axis];
        total.blocked[axis] = total.blocked[axis] || part.blocked[axis];
        total.unknown[axis] = total.unknown[axis] || part.unknown[axis];
    }
    if (part.lastCollision.status != CollisionStatus::Clear) total.lastCollision = part.lastCollision;
    total.status = part.status;
}

// Only a downward known-solid witness can establish support; unknown space is a barrier
bool updateSupport(const World& world, PlayerBody& body, PlayerPhysicsState& state,
                   PlayerMoveResult& total, std::size_t maxCells) {
    state.grounded = false;
    state.support = GroundSupport::None;
    if (state.verticalVelocity > 0.0) return true;
    Aabb box;
    if (!playerBounds(body, box)) return false;
    const auto probe = sweepWorldAxis(world, box, 1, -PlayerGroundProbe, maxCells);
    total.queriedCells += probe.collision.queriedCells;
    if (probe.collision.status == CollisionStatus::Clear) return true;
    total.lastCollision = probe.collision;
    if (probe.collision.status == CollisionStatus::RegionMissing) {
        state.support = GroundSupport::Unknown;
        return true;
    }
    if (probe.collision.status != CollisionStatus::Solid) return false;
    const auto snap = movePlayer(world, body, {0.0, probe.distance, 0.0}, maxCells);
    collectMotion(total, snap);
    if (snap.status != PlayerMoveStatus::Completed) return false;
    state.grounded = true;
    state.support = GroundSupport::Solid;
    state.verticalVelocity = 0.0;
    return true;
}

} // namespace

void invalidatePlayerHistory(PlayerPhysicsState& state) {
    state.history.valid = false;
}

void pausePlayerPhysics(PlayerPhysicsState& state) {
    state.accumulator = 0.0;
    state.jumpPending = false;
    invalidatePlayerHistory(state);
}

void setPlayerFlying(PlayerPhysicsState& state, bool enabled) {
    if (state.flying == enabled) return;
    state.flying = enabled;
    state.fastSwim = false;
    state.verticalVelocity = 0;
    state.grounded = false;
    state.support = GroundSupport::None;
    pausePlayerPhysics(state);
}

PlayerPhysicsResult advancePlayerPhysics(const World& world, PlayerBody& player, PlayerPhysicsState& state,
    const CollisionVector& horizontalVelocity, bool jumpPressed, double frameSeconds, std::size_t maxCells,bool swimUp, SwimInput swim) {
    PlayerPhysicsResult result;
    if (!std::isfinite(swim.pitchRadians) || swim.forward < -1 || swim.forward > 1) return result;
    if (!std::isfinite(frameSeconds) || frameSeconds < 0.0
        || !std::isfinite(state.verticalVelocity) || state.verticalVelocity < -PlayerFallSpeedLimit
        || state.verticalVelocity > PlayerJumpSpeed || !std::isfinite(state.accumulator)
        || state.accumulator < 0.0 || state.accumulator >= PlayerPhysicsTick) return result;
    for (double value : horizontalVelocity) if (!std::isfinite(value)) return result;
    if (state.flying) {
        if (std::hypot(horizontalVelocity[0],horizontalVelocity[1],horizontalVelocity[2]) > PlayerFlightSpeed + 1e-6) return result;
    } else if (horizontalVelocity[1] != 0.0
        || std::hypot(horizontalVelocity[0], horizontalVelocity[2]) > PlayerSprintSpeed + 1e-6) return result;

    PlayerBody candidate = player;
    PlayerPhysicsState next = state;
    // Validate even a zero-tick frame: a development edit may invalidate the current body
    result.motion = movePlayer(world, candidate, {}, maxCells);
    if (result.motion.status != PlayerMoveStatus::Completed) {
        result.status = PlayerPhysicsStatus::MovementFailed;
        return result;
    }
    // Consume the key edge once, even on a render frame shorter than a physics tick.
    if(swim.toggle && !next.flying){
        const auto water=waterContact(world,candidate);
        if(next.fastSwim || water.fraction>=.5)next.fastSwim=!next.fastSwim;
    }
    const double accepted = std::min(frameSeconds, PlayerPhysicsMaxFrame);
    result.discardedSeconds = frameSeconds - accepted;
    next.accumulator += accepted;
    next.jumpPending = next.jumpPending || jumpPressed;
    // This tolerance belongs only to clock arithmetic, never to collision geometry
    const std::size_t ticks = std::min(PlayerPhysicsMaxTicks,
        static_cast<std::size_t>(std::floor((next.accumulator + 1e-12) / PlayerPhysicsTick)));
    for (std::size_t tick = 0; tick < ticks; ++tick) {
        const PlayerBody previous = candidate;
        if (!next.flying && !updateSupport(world, candidate, next, result.motion, maxCells)) {
            result.status = PlayerPhysicsStatus::SupportFailed;
            result.motion.applied = {};
            return result;
        }
        auto water=waterContact(world,candidate);
        const bool compact=next.compactPose;
        updateSwimPose(world,candidate,next,water,maxCells);
        if(compact!=next.compactPose)water=waterContact(world,candidate);
        next.swimming=!next.flying&&water.fraction>.10;
        if (next.jumpPending && !next.flying && !next.swimming) {
            if (next.grounded) {
                next.verticalVelocity = PlayerJumpSpeed;
                next.grounded = false;
                next.support = GroundSupport::None;
                result.jumped = true;
            }
            next.jumpPending = false; // No air jump, landing buffer or automatic repeat
        }
        if (next.flying) { next.verticalVelocity = 0; next.grounded = false; next.support = GroundSupport::None; next.jumpPending = false; }
        else if(next.fastSwim){
            next.jumpPending=false;
            const bool moving=horizontalVelocity[0]!=0 || horizontalVelocity[2]!=0;
            const double rise=moving ? std::sqrt(.5) : 1.;
            const double vertical=swimUp ? rise : swim.forward*std::sin(swim.pitchRadians);
            next.verticalVelocity=PlayerWalkSpeed*vertical;
        }
        else if(next.swimming){
            next.jumpPending=false;
            next.verticalVelocity=std::clamp(next.verticalVelocity,-4.,3.5);
            next.verticalVelocity=(next.verticalVelocity+(swimUp?11.:-3.)*PlayerPhysicsTick)*std::exp(-2.5*PlayerPhysicsTick);
        }else next.verticalVelocity = std::max(-PlayerFallSpeedLimit,
            next.verticalVelocity - PlayerGravity * PlayerPhysicsTick);
        double horizontalScale=next.swimming?.5:1.;
        if(next.fastSwim){
            // Reserve part of one speed budget for diving or rising.
            const double speed=std::hypot(horizontalVelocity[0],horizontalVelocity[2]);
            const double remaining=PlayerWalkSpeed*PlayerWalkSpeed-next.verticalVelocity*next.verticalVelocity;
            horizontalScale=speed>0 ? std::sqrt(std::max(0.,remaining))/speed : 0.;
        }
        const double coupling=next.swimming?water.fraction:0.;
        const auto movement = movePlayer(world, candidate,
            {(horizontalVelocity[0]*horizontalScale+coupling*water.current[0])*PlayerPhysicsTick,
             (next.flying ? horizontalVelocity[1] : next.verticalVelocity+coupling*water.current[1]) * PlayerPhysicsTick,
             (horizontalVelocity[2]*horizontalScale+coupling*water.current[2])*PlayerPhysicsTick}, maxCells);
        collectMotion(result.motion, movement);
        if (movement.status != PlayerMoveStatus::Completed) {
            result.status = PlayerPhysicsStatus::MovementFailed;
            result.motion.applied = {};
            return result;
        }
        // Unknown streaming space blocks displacement without erasing fall momentum.
        if (movement.blocked[1] && !movement.unknown[1]) next.verticalVelocity = 0.0;
        if (!next.flying && !updateSupport(world, candidate, next, result.motion, maxCells)) {
            result.status = PlayerPhysicsStatus::SupportFailed;
            result.motion.applied = {};
            return result;
        }
        next.history.previous = previous;
        next.history.current = candidate;
        next.history.valid = true;
        ++result.ticks;
    }
    next.accumulator = std::max(0.0, next.accumulator - ticks * PlayerPhysicsTick);
    player = candidate;
    state = next;
    result.status = PlayerPhysicsStatus::Completed;
    return result;
}
