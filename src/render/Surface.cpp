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
                        const BlockQuery neighbor = queryBlock(world, static_cast<int>(nx), static_cast<int>(ny), static_cast<int>(nz));
                        if (neighbor.status == BlockQueryStatus::RegionMissing) {
                            ++result.missingNeighborFaces;
                        } else if (isOpaqueFullCube(neighbor.type)) {
                            continue;
                        }
                    }
                    result.faces.push_back({position, step.direction, owner});
                }
            }
        }
    }
    return result;
}
