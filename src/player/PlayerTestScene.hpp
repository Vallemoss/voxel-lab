// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_PLAYER_TEST_SCENE_HPP
#define VOXEL_LAB_PLAYER_TEST_SCENE_HPP

#include "world/World.hpp"

constexpr int PlayerSceneHalfSize = 16;
constexpr int PlayerSceneFloorY = 8;
constexpr std::size_t PlayerSceneBlockCount = 1055;
// Gameplay arena, separate from initializeTestWorld and its 27-block CPU fixture
bool initializePlayerTestWorld(World& world);
// Explicitly restore a missing arena region; existing/foreign regions are refused
bool restorePlayerTestRegion(World& world, const GridPosition& region);

#endif