// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_SURFACE_HPP
#define VOXEL_LAB_SURFACE_HPP

#include "world/Block.hpp"
#include "world/Coordinates.hpp"

#include <cstddef>
#include <array>
struct Chunk;
#include <vector>

struct World;

enum class FaceDirection {
    PositiveX, NegativeX,
    PositiveY, NegativeY,
    PositiveZ, NegativeZ
};

// Global owner address and material; no GPU vertices or save-format IDs
struct ExposedFace {
    GridPosition block;
    FaceDirection direction;
    BlockType type;
};

enum class SurfaceStatus {
    Ready,
    RegionMissing,
    CoordinateOutOfRange
};

struct ChunkSurface {
    SurfaceStatus status = SurfaceStatus::RegionMissing;
    std::vector<ExposedFace> faces;
    std::size_t solidBlocks = 0;
    std::size_t missingNeighborFaces = 0;
    std::size_t coordinateBoundaryFaces = 0;
};

// Missing neighbors expose provisional faces; rebuild after neighbor changes
ChunkSurface buildChunkSurface(const World& world, const GridPosition& chunkPosition);
ChunkSurface buildChunkSurface(const Chunk&,const std::array<const Chunk*,6>&,const GridPosition&);

#endif
