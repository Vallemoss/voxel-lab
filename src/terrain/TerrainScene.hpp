// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_TERRAIN_SCENE_HPP
#define VOXEL_LAB_TERRAIN_SCENE_HPP

#include "Terrain.hpp"
#include "world/World.hpp"
#include "player/PlayerBody.hpp"
#include <memory>

inline constexpr int TerrainSceneHalfSize=16;
inline constexpr std::size_t TerrainSceneRegionCount=8;
inline constexpr int TerrainSceneKnownTop=2*RegionHeight*ChunkSize-1;
inline constexpr std::size_t TerrainSpawnColumnLimit=4*TerrainSceneHalfSize*TerrainSceneHalfSize;

// Build a new owned World; invalid settings/allocation failure return null.
// Existing worlds are never modified by this startup factory.
std::unique_ptr<World> createTerrainWorld(const TerrainSettings& settings);

enum class TerrainSpawnStatus { Placed, InvalidBody, NoSafePosition };
struct TerrainSpawnResult {
    TerrainSpawnStatus status=TerrainSpawnStatus::InvalidBody;
    std::size_t testedColumns=0;
    std::size_t queriedCells=0; // Point, body-clearance and support queries; not elapsed time.
};

// Read actual stored blocks in bounded center-out order; commit the body only on success.
TerrainSpawnResult trySpawnTerrainPlayer(const World& world,PlayerBody& player);

#endif