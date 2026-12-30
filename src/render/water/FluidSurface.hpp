// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "render/streaming/TerrainVisual.hpp"
#include "render/horizon/HorizonMesh.hpp"
struct FluidMeshData {
 std::vector<HorizonVertex> vertices;
 std::vector<std::uint32_t> indices;
 std::size_t waterIndices=0,lavaIndices=0;
 bool ready=false;
};
FluidMeshData buildFluidSurface(const TerrainRegionSet&,GridPosition,TerrainVisualCache* =nullptr);
