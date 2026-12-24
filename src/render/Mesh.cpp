// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Mesh.hpp"
#include "world/World.hpp"

#include <limits>

namespace {

std::size_t faceMaterial(const ExposedFace& face) {
    if (face.type == BlockType::Dirt) return DirtMaterial;
    if (face.direction == FaceDirection::PositiveY) return GrassTopMaterial;
    if (face.direction == FaceDirection::NegativeY) return DirtMaterial;
    return GrassSideMaterial;
}

// Counterclockwise from outside; UV orientation matches the original cube
std::array<MeshVertex, 4> faceCorners(FaceDirection direction) {
    switch (direction) {
        case FaceDirection::PositiveX: return {{{0.5f,-0.5f,0.5f,0,0}, {0.5f,-0.5f,-0.5f,1,0}, {0.5f,0.5f,-0.5f,1,1}, {0.5f,0.5f,0.5f,0,1}}};
        case FaceDirection::NegativeX: return {{{-0.5f,-0.5f,-0.5f,0,0}, {-0.5f,-0.5f,0.5f,1,0}, {-0.5f,0.5f,0.5f,1,1}, {-0.5f,0.5f,-0.5f,0,1}}};
        case FaceDirection::PositiveY: return {{{-0.5f,0.5f,0.5f,0,0}, {0.5f,0.5f,0.5f,1,0}, {0.5f,0.5f,-0.5f,1,1}, {-0.5f,0.5f,-0.5f,0,1}}};
        case FaceDirection::NegativeY: return {{{-0.5f,-0.5f,-0.5f,0,0}, {0.5f,-0.5f,-0.5f,1,0}, {0.5f,-0.5f,0.5f,1,1}, {-0.5f,-0.5f,0.5f,0,1}}};
        case FaceDirection::PositiveZ: return {{{-0.5f,-0.5f,0.5f,0,0}, {0.5f,-0.5f,0.5f,1,0}, {0.5f,0.5f,0.5f,1,1}, {-0.5f,0.5f,0.5f,0,1}}};
        case FaceDirection::NegativeZ: return {{{0.5f,-0.5f,-0.5f,0,0}, {-0.5f,-0.5f,-0.5f,1,0}, {-0.5f,0.5f,-0.5f,1,1}, {0.5f,0.5f,-0.5f,0,1}}};
    }
    return {};
}

} // namespace

ChunkMeshData buildChunkMesh(const World& world, const GridPosition& chunkPosition) {
    static_assert(ChunkCellCount <= std::numeric_limits<std::uint32_t>::max() / 24, "Chunk vertices must fit the index type");
    const ChunkSurface surface = buildChunkSurface(world, chunkPosition);
    ChunkMeshData mesh;
    mesh.status = surface.status;
    mesh.opaqueBlocks = surface.solidBlocks;
    mesh.missingNeighborFaces = surface.missingNeighborFaces;
    mesh.coordinateBoundaryFaces = surface.coordinateBoundaryFaces;
    if (mesh.status != SurfaceStatus::Ready) return mesh;

    mesh.vertices.reserve(surface.faces.size() * 4);
    mesh.indices.reserve(surface.faces.size() * 6);
    std::array<bool, ChunkCellCount> represented{};
    constexpr std::array<std::uint32_t, 6> QuadIndices = {0, 1, 2, 2, 3, 0};
    for (std::size_t material = 0; material < BlockMaterialCount; ++material) {
        IndexRange& range = mesh.materials[material];
        range.firstIndex = mesh.indices.size();
        for (const ExposedFace& face : surface.faces) {
            if (faceMaterial(face) != material) continue;
            const GridPosition local = splitBlockPosition(face.block).local;
            const std::size_t cell = static_cast<std::size_t>(local.x) + static_cast<std::size_t>(ChunkSize)
                * (static_cast<std::size_t>(local.z) + static_cast<std::size_t>(ChunkSize) * local.y);
            if (!represented[cell]) {
                represented[cell] = true;
                ++mesh.representedBlocks;
            }
            const auto firstVertex = static_cast<std::uint32_t>(mesh.vertices.size());
            for (MeshVertex vertex : faceCorners(face.direction)) {
                vertex.x += static_cast<float>(local.x);
                vertex.y += static_cast<float>(local.y);
                vertex.z += static_cast<float>(local.z);
                if (!includePoint(mesh.localBounds,{vertex.x,vertex.y,vertex.z})) {
                    ChunkMeshData failed;failed.status=SurfaceStatus::CoordinateOutOfRange;return failed;
                }
                mesh.vertices.push_back(vertex);
            }
            for (std::uint32_t offset : QuadIndices) mesh.indices.push_back(firstVertex + offset);
        }
        range.indexCount = mesh.indices.size() - range.firstIndex;
    }
    return mesh;
}