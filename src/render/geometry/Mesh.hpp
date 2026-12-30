// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_MESH_HPP
#define VOXEL_LAB_MESH_HPP

#include "Surface.hpp"
#include "Bounds.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

constexpr std::size_t GrassSideMaterial = 0;
constexpr std::size_t GrassTopMaterial = 1;
constexpr std::size_t DirtMaterial = 2;
constexpr std::size_t BlockMaterialCount = 3;

// One quad per opaque/air interface, with four distinct vertices per face.
using MeshIndex = std::uint16_t;

struct MeshVertex {
    float x, y, z;
    float u, v;
    bool stone = false;
    std::uint8_t normal = 0;
    std::uint8_t material = 0;
};

// Units are indices here; convert to bytes only at the OpenGL draw call
struct IndexRange {
    std::size_t firstIndex = 0;
    std::size_t indexCount = 0;
};

struct ChunkMeshData {
    SurfaceStatus status = SurfaceStatus::RegionMissing;
    Bounds3 localBounds; // Tight geometry bounds, including flat meshes
    std::vector<MeshVertex> vertices;
    std::vector<MeshIndex> indices;
    std::array<IndexRange, BlockMaterialCount> materials{};
    std::size_t opaqueBlocks = 0;
    std::size_t representedBlocks = 0;
    std::size_t missingNeighborFaces = 0;
    std::size_t coordinateBoundaryFaces = 0;
};

// Vertices are chunk-local; buffers have one contiguous index range per texture
ChunkMeshData buildChunkMesh(const World& world, const GridPosition& chunkPosition);
ChunkMeshData buildChunkMesh(const ChunkSurface&);

#endif
