// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_PACKED_VERTEX_HPP
#define VOXEL_LAB_PACKED_VERTEX_HPP

#include "Mesh.hpp"
#include "world/Chunk.hpp"
#include <cstdint>

// Full-cube corners have exact integer coordinates after the half-cell shift.
struct PackedVertex {
    std::uint8_t x, y, z, uv;
};
static_assert(sizeof(PackedVertex) == 4 && ChunkSize <= 255);

inline bool packVertex(const MeshVertex& source, PackedVertex& result) {
    auto corner = [](float value, std::uint8_t& out) {
        if (!(value >= -0.5f && value <= ChunkSize - 0.5f)) return false;
        out = static_cast<std::uint8_t>(value + 0.5f);
        return static_cast<float>(out) - 0.5f == value;
    };
    if(source.normal>5 || source.material>3)return false;
    if ((source.u != 0 && source.u != 1) || (source.v != 0 && source.v != 1)) return false;
    result.uv = static_cast<std::uint8_t>(source.u + 2 * source.v + 4 * source.stone + 8 * source.normal + 64 * (source.stone?3:source.material));
    return corner(source.x, result.x) && corner(source.y, result.y) && corner(source.z, result.z);
}
#endif
