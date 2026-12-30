// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/TerrainRegions.hpp"
#include "render/geometry/Mesh.hpp"
#include <optional>

struct TerrainVisualCache {
 std::optional<TerrainSettings> settings;
 std::map<ChunkKey,Chunk> chunks;
 std::size_t hits=0,sourceReads=0,primedColumns=0;
 bool verticalBatching=false;
 static constexpr std::size_t Limit=4096;
};
bool readTerrainVisualChunk(const TerrainRegionSet&,GridPosition,Chunk&,TerrainVisualCache* =nullptr);
ChunkMeshData buildTerrainVisualMesh(const TerrainRegionSet&,GridPosition,TerrainVisualCache* =nullptr);
// The caller supplies the generated column height; stored cells always take precedence.
BlockType readTerrainVisualCell(const TerrainRegionSet&,GridPosition,int generatedHeight);
void invalidateTerrainVisualCache(TerrainVisualCache&,GridPosition block);
