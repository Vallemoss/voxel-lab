// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "PlayerView.hpp"
#include <algorithm>
#include <cmath>

namespace {
bool sameShape(const PlayerBody& a, const PlayerBody& b) {
    return a.width == b.width && a.height == b.height && a.eyeHeight == b.eyeHeight;
}
bool sameBody(const PlayerBody& a, const PlayerBody& b) {
    return sameShape(a,b) && a.feet == b.feet;
}
} // namespace

const char* playerViewModeName(PlayerViewMode mode) {
    switch (mode) {
        case PlayerViewMode::Disabled: return "disabled";
        case PlayerViewMode::HistoryReset: return "history reset";
        case PlayerViewMode::HistoryMismatch: return "history mismatch";
        case PlayerViewMode::BlockedHistory: return "blocked history";
        default: return "interpolated";
    }
}

PlayerView samplePlayerView(const World& world, const PlayerBody& player, const PlayerPhysicsState& physics,
    bool interpolate, std::size_t maxCells) {
    PlayerView result;
    Aabb currentBox;
    if (!playerBounds(player,currentBox) || !playerEyePosition(player,result.eye)) return result;
    if (!std::isfinite(physics.accumulator) || physics.accumulator < 0.0 || physics.accumulator >= PlayerPhysicsTick) {
        result.status = PlayerViewStatus::InvalidTiming;
        return result;
    }
    result.safety = queryWorldBox(world,currentBox,maxCells);
    result.queriedCells = result.safety.queriedCells;
    if (result.safety.status != CollisionStatus::Clear) {
        result.status = PlayerViewStatus::CurrentUnavailable;
        return result;
    }
    result.status = PlayerViewStatus::Ready;
    result.body = player;
    if (!interpolate) { result.mode = PlayerViewMode::Disabled;return result; }
    if (!physics.history.valid) return result;

    const auto& previous = physics.history.previous;
    Aabb previousBox;
    CollisionVector previousEye;
    const double maximumStep = (PlayerSprintSpeed + std::max(PlayerJumpSpeed,PlayerFallSpeedLimit))
        * PlayerPhysicsTick + 2.0 * PlayerGroundProbe;
    if (!sameBody(physics.history.current,player) || !sameShape(previous,player)
        || !playerBounds(previous,previousBox) || !playerEyePosition(previous,previousEye)
        || std::hypot(player.feet[0]-previous.feet[0],player.feet[1]-previous.feet[1],
                      player.feet[2]-previous.feet[2]) > maximumStep) {
        result.mode = PlayerViewMode::HistoryMismatch;
        return result;
    }
    // A free union box proves every straight interpolated body pose is in known Air
    Aabb envelope = currentBox;
    for (int axis = 0; axis < 3; ++axis) {
        envelope.min[axis] = std::min(currentBox.min[axis],previousBox.min[axis]);
        envelope.max[axis] = std::max(currentBox.max[axis],previousBox.max[axis]);
    }
    result.safety = queryWorldBox(world,envelope,maxCells);
    result.queriedCells += result.safety.queriedCells;
    if (result.safety.status != CollisionStatus::Clear) {
        result.mode = PlayerViewMode::BlockedHistory;
        return result;
    }
    PlayerBody visual = player;
    const double alpha = std::clamp(physics.accumulator / PlayerPhysicsTick,0.0,1.0);
    for (int axis = 0; axis < 3; ++axis) visual.feet[axis] = std::lerp(previous.feet[axis],player.feet[axis],alpha);
    Aabb visualBox;
    CollisionVector eye;
    if (!playerBounds(visual,visualBox) || !playerEyePosition(visual,eye)) {
        result.mode = PlayerViewMode::BlockedHistory;
        return result;
    }
    // Recheck the actual rounded result; never rely on real-number algebra alone
    result.safety = queryWorldBox(world,visualBox,maxCells);
    result.queriedCells += result.safety.queriedCells;
    if (result.safety.status != CollisionStatus::Clear) {
        result.mode = PlayerViewMode::BlockedHistory;
        return result;
    }
    result.mode = PlayerViewMode::Interpolated;
    result.body = visual;
    result.eye = eye;
    result.alpha = alpha;
    return result;
}
