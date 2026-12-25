// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/TerrainRegions.hpp"
#include "Mesh.hpp"

// Read actual retained edits first; deterministic generation fills absent read-only chunks.
bool readTerrainVisualChunk(const TerrainRegionSet&,GridPosition,Chunk&);
ChunkMeshData buildTerrainVisualMesh(const TerrainRegionSet&,GridPosition);
