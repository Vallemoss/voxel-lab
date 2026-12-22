// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "PlayerBody.hpp"
#include <cmath>

bool playerBounds(const PlayerBody& player, Aabb& result) {
    if (!std::isfinite(player.width) || !std::isfinite(player.height) || !std::isfinite(player.eyeHeight)
        || player.width <= 0.0 || player.height <= 0.0
        || player.eyeHeight <= 0.0 || player.eyeHeight >= player.height) return false;
    const double half = player.width * 0.5;
    const Aabb box{{player.feet[0] - half, player.feet[1], player.feet[2] - half},
                   {player.feet[0] + half, player.feet[1] + player.height, player.feet[2] + half}};
    if (!validAabb(box)) return false;
    result = box;
    return true;
}

bool playerEyePosition(const PlayerBody& player, CollisionVector& result) {
    Aabb box;
    if (!playerBounds(player, box)) return false;
    const CollisionVector eye{player.feet[0], player.feet[1] + player.eyeHeight, player.feet[2]};
    // Rounding at very large coordinates must not collapse the eye onto a body face
    if (!std::isfinite(eye[1]) || eye[1] <= box.min[1] || eye[1] >= box.max[1]) return false;
    result = eye;
    return true;
}

bool setPlayerEyePosition(PlayerBody& player, const CollisionVector& eye) {
    for (double coordinate : eye) if (!std::isfinite(coordinate)) return false;
    PlayerBody candidate = player;
    candidate.feet = {eye[0], eye[1] - player.eyeHeight, eye[2]};
    CollisionVector actualEye;
    if (!playerEyePosition(candidate, actualEye)) return false;
    player = candidate;
    return true;
}