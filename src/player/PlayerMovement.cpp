// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "PlayerMovement.hpp"
#include "world/World.hpp"
#include <algorithm>
#include <cmath>

CollisionResult tryPlacePlayerAtEye(const World& world, PlayerBody& player, const CollisionVector& eye, std::size_t maxCells) {
    PlayerBody candidate = player;
    Aabb box;
    if (!setPlayerEyePosition(candidate, eye) || !playerBounds(candidate, box)) return {};
    const auto result = queryWorldBox(world, box, maxCells);
    if (result.status == CollisionStatus::Clear) player = candidate;
    return result;
}

PlayerMoveResult movePlayer(const World& world, PlayerBody& player, const CollisionVector& displacement, std::size_t maxCells) {
    PlayerMoveResult result;
    double maximum = 0.0;
    for (double value : displacement) {
        if (!std::isfinite(value)) return result;
        maximum = std::max(maximum, std::abs(value));
    }
    if (std::hypot(displacement[0], displacement[1], displacement[2]) > PlayerAxisStep * PlayerMaxMoveSteps) return result;
    Aabb initial;
    CollisionVector eye;
    if (!playerBounds(player, initial) || !playerEyePosition(player, eye)) {
        result.status = PlayerMoveStatus::InvalidBody;
        return result;
    }
    result.lastCollision = queryWorldBox(world, initial, maxCells);
    result.queriedCells = result.lastCollision.queriedCells;
    if (result.lastCollision.status != CollisionStatus::Clear) {
        result.status = result.lastCollision.status == CollisionStatus::Solid || result.lastCollision.status == CollisionStatus::RegionMissing
            ? PlayerMoveStatus::InitialBlocked : PlayerMoveStatus::QueryFailed;
        return result;
    }
    const std::size_t steps = maximum == 0.0 ? 0 : static_cast<std::size_t>(std::ceil(maximum / PlayerAxisStep));
    if (steps > PlayerMaxMoveSteps) return result;
    PlayerBody candidate = player;
    for (std::size_t step = 0; step < steps; ++step) {
        for (int axis = 0; axis < 3; ++axis) {
            const double requested = displacement[axis] / static_cast<double>(steps);
            if (requested == 0.0) continue;
            Aabb box;
            if (!playerBounds(candidate, box)) { result.status = PlayerMoveStatus::InvalidBody;return result; }
            const auto sweep = sweepWorldAxis(world, box, axis, requested, maxCells);
            result.queriedCells += sweep.collision.queriedCells;
            if (sweep.collision.status != CollisionStatus::Clear && sweep.collision.status != CollisionStatus::Solid
                && sweep.collision.status != CollisionStatus::RegionMissing) {
                result.lastCollision = sweep.collision;result.status = PlayerMoveStatus::QueryFailed;return result;
            }
            if (sweep.collision.status != CollisionStatus::Clear) {
                result.blocked[axis] = true;result.unknown[axis] = result.unknown[axis] || sweep.collision.status == CollisionStatus::RegionMissing;result.lastCollision = sweep.collision;
            }
            PlayerBody advanced = candidate;
            advanced.feet[axis] += sweep.distance;
            if (sweep.collision.status != CollisionStatus::Clear) {
                const auto p = sweep.collision.block;
                const int center[3] = {p.x, p.y, p.z};
                const double face = center[axis] + (requested > 0.0 ? -0.5 : 0.5);
                const double extent = axis == 1 ? (requested > 0.0 ? candidate.height : 0.0) : candidate.width * 0.5;
                const double contact = requested > 0.0 ? face - extent : face + extent;
                // Anchor to the face, bounded by this segment; avoid cancellation near feet coordinate zero
                advanced.feet[axis] = requested > 0.0
                    ? std::clamp(contact, candidate.feet[axis], candidate.feet[axis] + requested)
                    : std::clamp(contact, candidate.feet[axis] + requested, candidate.feet[axis]);
            }
            bool accepted = false;
            for (std::size_t correction = 0; correction < PlayerContactAdjustments; ++correction) {
                if (!playerBounds(advanced, box) || !playerEyePosition(advanced, eye)) break;
                const auto check = queryWorldBox(world, box, maxCells);
                result.queriedCells += check.queriedCells;
                if (check.status == CollisionStatus::Clear) { accepted = true;break; }
                if (check.status != CollisionStatus::Solid && check.status != CollisionStatus::RegionMissing) break;
                result.blocked[axis] = true;result.unknown[axis] = result.unknown[axis] || check.status == CollisionStatus::RegionMissing;result.lastCollision = check;
                // Retract by a representable value; never expand a global collision tolerance
                advanced.feet[axis] = std::nextafter(advanced.feet[axis], candidate.feet[axis]);
            }
            if (!accepted) { result.status = PlayerMoveStatus::PrecisionFailure;return result; }
            candidate = advanced;
        }
    }
    for (int axis = 0; axis < 3; ++axis) result.applied[axis] = candidate.feet[axis] - player.feet[axis];
    player = candidate;
    result.status = PlayerMoveStatus::Completed;
    return result;
}