// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_PLAYER_BODY_HPP
#define VOXEL_LAB_PLAYER_BODY_HPP

#include "Collision.hpp"

struct PlayerBody {
    CollisionVector feet{0.0, 0.0, 0.0}; // Global bottom-center, not camera/render position
    double width = 0.6; // Same extent on X and Z; prototype world units
    double height = 1.8;
    double eyeHeight = 1.62; // Relative to feet, strictly inside the body height
};

// Invalid/nonrepresentable geometry leaves the output or body unchanged
bool playerBounds(const PlayerBody& player, Aabb& result);
bool playerEyePosition(const PlayerBody& player, CollisionVector& result);
bool setPlayerEyePosition(PlayerBody& player, const CollisionVector& eye);

#endif