// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_TERRAIN_CHUNK_HPP
#define VOXEL_LAB_TERRAIN_CHUNK_HPP

#include "Terrain.hpp"
#include "world/Chunk.hpp"

enum class TerrainChunkStatus { Ready, InvalidSettings, CoordinateOutOfRange };

// Initial chunk data, addressed by global chunk coordinates; no World writes or allocation.
// Failure preserves output. Apply successful data through tracked World operations.
TerrainChunkStatus sampleTerrainChunk(const TerrainSettings& settings,
    const GridPosition& chunkPosition,Chunk& output);

#endif