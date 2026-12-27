// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_TERRAIN_LOADING_HPP
#define VOXEL_LAB_TERRAIN_LOADING_HPP

#include "terrain/TerrainStream.hpp"
#include "diagnostics/LoadingTimings.hpp"
#include "render/Renderer.hpp"

// Work limits per active gameplay frame, independent of the simulation tick count.
inline constexpr std::size_t TerrainMeshBudget = 2;
inline constexpr std::size_t TerrainKeyBudget = 16;

struct TerrainLoading {
    std::optional<TerrainTransition> job;
    MeshBatch meshes;

    // Local edits use rebaseTerrainEdit. Reset/replacement and GL shutdown still cancel.
    void cancel() noexcept;
};

bool rebaseTerrainEdit(TerrainLoading&,const GridPosition&,BlockType before,BlockType after);

StreamStatus advanceTerrainLoading(TerrainLoading& loading, TerrainStream& stream, RendererState& renderer,
                                   const PlayerBody& player, LoadingTimings* timings=nullptr, const CollisionVector& velocity={});

#endif
