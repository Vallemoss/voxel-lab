// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Mesh.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "world/World.hpp"

#include <algorithm>
#include <limits>

namespace {

std::size_t faceMaterial(const ExposedFace& face) {
    if (face.type != BlockType::Grass) return DirtMaterial;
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

ChunkMeshData buildChunkMesh(const World& world,const GridPosition& chunkPosition){return buildChunkMesh(buildChunkSurface(world,chunkPosition));}

ChunkMeshData buildChunkMesh(const ChunkSurface& surface) {
    // Each axis has N*N lines, with at most N+1 interfaces per line, including seams.
    constexpr std::size_t maxFaces = 3 * ChunkSize * ChunkSize * (ChunkSize + 1);
    static_assert(4 * maxFaces - 1 <= std::numeric_limits<MeshIndex>::max());
    ChunkMeshData mesh;
    mesh.status = surface.status;
    mesh.opaqueBlocks = surface.solidBlocks;
    mesh.missingNeighborFaces = surface.missingNeighborFaces;
    mesh.coordinateBoundaryFaces = surface.coordinateBoundaryFaces;
    if (mesh.status != SurfaceStatus::Ready) return mesh;

    if (surface.faces.size() > maxFaces) {
        mesh.status = SurfaceStatus::CoordinateOutOfRange;
        return mesh;
    }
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
            const auto corners = faceCorners(face.direction);
            for (MeshVertex vertex : corners) {
                vertex.x += static_cast<float>(local.x);
                vertex.y += static_cast<float>(local.y);
                vertex.z += static_cast<float>(local.z);
                vertex.stone = face.type == BlockType::Stone;
                vertex.normal = static_cast<std::uint8_t>(face.direction);
                vertex.material=static_cast<std::uint8_t>(blockFaceLayer(face.type,static_cast<unsigned>(face.direction)));
                mesh.vertices.push_back(vertex);
            }

            // Opposite corners span an axis-aligned quad. All local coordinates are finite half-steps.
            const auto& a = mesh.vertices[firstVertex];
            const auto& b = mesh.vertices[firstVertex + 2];
            const BoundsPoint low{std::min(a.x,b.x), std::min(a.y,b.y), std::min(a.z,b.z)};
            const BoundsPoint high{std::max(a.x,b.x), std::max(a.y,b.y), std::max(a.z,b.z)};
            auto& bounds = mesh.localBounds;
            if (!bounds.present) bounds = {low, high, true};
            else for (int axis = 0; axis < 3; ++axis) {
                bounds.min[axis] = std::min(bounds.min[axis], low[axis]);
                bounds.max[axis] = std::max(bounds.max[axis], high[axis]);
            }
            for (std::uint32_t offset : QuadIndices) mesh.indices.push_back(static_cast<MeshIndex>(firstVertex + offset));
        }
        range.indexCount = mesh.indices.size() - range.firstIndex;
    }
    return mesh;
}
