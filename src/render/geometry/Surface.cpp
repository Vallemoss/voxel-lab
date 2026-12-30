// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Surface.hpp"
#include "render/lighting/SkyColumn.hpp"
#include "world/World.hpp"

#include <array>
#include <bit>
#include <cstdint>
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

} // namespace

ChunkSurface buildChunkSurface(const Chunk& target,const std::array<const Chunk*,6>& neighbors,const GridPosition& chunkPosition) {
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
    const Chunk* chunk=&target;

    result.status = SurfaceStatus::Ready;
    // X is contiguous in Chunk. Padding on Y/Z leaves seam cells for the neighbor checks.
    using Row = std::uint32_t;
    static_assert(ChunkSize < std::numeric_limits<Row>::digits);
    Row rows[ChunkSize + 2][ChunkSize + 2]{};
    Row opaque[ChunkSize + 2][ChunkSize + 2]{};
    std::size_t cell = 0;
    for (int y = 1; y <= ChunkSize; ++y) {
        for (int z = 1; z <= ChunkSize; ++z) {
            Row bits = 0;
            for (int x = 0; x < ChunkSize; ++x) {
                const auto type=chunk->blocks[cell++];
                bits |= Row(isOpaqueFullCube(type)) << x;
                opaque[y][z] |= Row(blocksDaylight(type)) << x;
            }
            rows[y][z] = bits;
            result.solidBlocks += std::popcount(bits);
        }
    }
    if (result.solidBlocks == 0) return result;

    // One stable view per face plane. A valid block origin bounds chunk +/- 1.
    static_assert(ChunkSize > 1);
    for (int y = 0; y < ChunkSize; ++y) {
        for (int z = 0; z < ChunkSize; ++z) {
            const Row bits = rows[y+1][z+1];
            const Row solid = opaque[y+1][z+1];
            const Row enclosed = (solid << 1) & (solid >> 1) & opaque[y][z+1] & opaque[y+2][z+1]
                               & opaque[y+1][z] & opaque[y+1][z+2];
            // Visit candidates in the original increasing X order.
            for (Row remaining = bits & ~enclosed; remaining; remaining &= remaining - 1) {
                const int x = std::countr_zero(remaining);
                const GridPosition position = {static_cast<int>(originX + x),
                    static_cast<int>(originY + y), static_cast<int>(originZ + z)};
                const auto owner = getChunkBlock(*chunk, x, y, z);
                for (const FaceStep& step : FaceSteps) {
                    const long long nx = static_cast<long long>(position.x) + step.offset.x;
                    const long long ny = static_cast<long long>(position.y) + step.offset.y;
                    const long long nz = static_cast<long long>(position.z) + step.offset.z;
                    const int lx = x + step.offset.x;
                    const int ly = y + step.offset.y;
                    const int lz = z + step.offset.z;
                    if (isInsideChunk(lx, ly, lz)) {
                        if (hidesFace(owner,getChunkBlock(*chunk, lx, ly, lz))) continue;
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
                            if (hidesFace(owner,getChunkBlock(*neighbor, wrap(lx), wrap(ly), wrap(lz)))) continue;
                        }
                    }
                    result.faces.push_back({position, step.direction, owner});
                }
            }
        }
    }
    return result;
}

ChunkSurface buildChunkSurface(const World& world,const GridPosition& position) {
 for(int coordinate:{position.x,position.y,position.z})
  if(!fitsBlockCoordinate(std::int64_t(coordinate)*ChunkSize)||!fitsBlockCoordinate(std::int64_t(coordinate)*ChunkSize+ChunkSize-1)){ChunkSurface out;out.status=SurfaceStatus::CoordinateOutOfRange;return out;}
 const auto* region=findRegion(world,splitChunkPosition(position).region);if(!region)return {};
 const auto* target=findRegionChunk(*region,position);if(!target)return {};
 std::array<const Chunk*,6> neighbors{};
 for(std::size_t i=0;i<FaceSteps.size();++i){auto d=FaceSteps[i].offset;GridPosition key{position.x+d.x,position.y+d.y,position.z+d.z};
  if(auto adjacent=findRegion(world,splitChunkPosition(key).region))neighbors[i]=findRegionChunk(*adjacent,key);
 }
 return buildChunkSurface(*target,neighbors,position);
}
