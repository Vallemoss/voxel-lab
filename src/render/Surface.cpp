// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Surface.hpp"
#include "world/World.hpp"

#include <array>
#include <limits>

namespace {

struct FaceStep {
    FaceDirection direction;
    GridPosition offset;
};

constexpr std::array<FaceStep, 6> FaceSteps = {{{FaceDirection::PositiveX, {1, 0, 0}},
    {FaceDirection::NegativeX, {-1, 0, 0}}, {FaceDirection::PositiveY, {0, 1, 0}},
    {FaceDirection::NegativeY, {0, -1, 0}}, {FaceDirection::PositiveZ, {0, 0, 1}},
    {FaceDirection::NegativeZ, {0, 0, -1}}}};

bool fitsBlockCoordinate(long long value) {
    return value >= std::numeric_limits<int>::min() && value <= std::numeric_limits<int>::max();
}

// Only the two current full opaque block types participate in this extractor
bool isOpaqueFullCube(BlockType type) {
    return type == BlockType::Grass || type == BlockType::Dirt;
}

} // namespace

ChunkSurface buildChunkSurface(const World& world, const GridPosition& chunkPosition) {
    ChunkSurface result;
    const long long originX = static_cast<long long>(chunkPosition.x) * ChunkSize;
    const long long originY = static_cast<long long>(chunkPosition.y) * ChunkSize;
    const long long originZ = static_cast<long long>(chunkPosition.z) * ChunkSize;
    if (!fitsBlockCoordinate(originX) || !fitsBlockCoordinate(originX + ChunkSize - 1)
        || !fitsBlockCoordinate(originY) || !fitsBlockCoordinate(originY + ChunkSize - 1)
        || !fitsBlockCoordinate(originZ) || !fitsBlockCoordinate(originZ + ChunkSize - 1)) {
        result.status = SurfaceStatus::CoordinateOutOfRange;
        return result;
    }
    const auto* region = findRegion(world, splitChunkPosition(chunkPosition).region);
    if (!region) return result;
    const Chunk* chunk = findRegionChunk(*region, chunkPosition);
    if (!chunk) return result;

    // One stable view per face plane. A valid block origin bounds chunk +/- 1.
    static_assert(ChunkSize > 1);
    std::array<const Chunk*, FaceSteps.size()> neighbors{};
    for (std::size_t i = 0; i < FaceSteps.size(); ++i) {
        const auto delta = FaceSteps[i].offset;
        const GridPosition key{chunkPosition.x + delta.x, chunkPosition.y + delta.y, chunkPosition.z + delta.z};
        if (const auto* adjacent = findRegion(world, splitChunkPosition(key).region))
            neighbors[i] = findRegionChunk(*adjacent, key);
    }
    result.status = SurfaceStatus::Ready;
    for (int y = 0; y < ChunkSize; ++y) {
        for (int z = 0; z < ChunkSize; ++z) {
            for (int x = 0; x < ChunkSize; ++x) {
                const GridPosition position = {static_cast<int>(originX + x),
                    static_cast<int>(originY + y), static_cast<int>(originZ + z)};
                const auto owner = getChunkBlock(*chunk, x, y, z);
                if (!isOpaqueFullCube(owner)) {
                    continue;
                }
                ++result.solidBlocks;
                for (const FaceStep& step : FaceSteps) {
                    const long long nx = static_cast<long long>(position.x) + step.offset.x;
                    const long long ny = static_cast<long long>(position.y) + step.offset.y;
                    const long long nz = static_cast<long long>(position.z) + step.offset.z;
                    const int lx = x + step.offset.x;
                    const int ly = y + step.offset.y;
                    const int lz = z + step.offset.z;
                    if (isInsideChunk(lx, ly, lz)) {
                        if (isOpaqueFullCube(getChunkBlock(*chunk, lx, ly, lz))) continue;
                    } else if (!fitsBlockCoordinate(nx) || !fitsBlockCoordinate(ny) || !fitsBlockCoordinate(nz)) {
                        // Close the edge of the current int-addressable domain
                        ++result.coordinateBoundaryFaces;
                    } else {
                        const auto* neighbor = neighbors[static_cast<std::size_t>(step.direction)];
                        if (!neighbor) {
                            ++result.missingNeighborFaces;
                        } else {
                            // Only a single axis wraps, by exactly one cell.
                            const auto wrap = [](int a) { return (a + ChunkSize) % ChunkSize; };
                            if (isOpaqueFullCube(getChunkBlock(*neighbor, wrap(lx), wrap(ly), wrap(lz)))) continue;
                        }
                    }
                    result.faces.push_back({position, step.direction, owner});
                }
            }
        }
    }
    return result;
}
