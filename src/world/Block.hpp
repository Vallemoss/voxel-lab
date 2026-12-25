// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_BLOCK_HPP
#define VOXEL_LAB_BLOCK_HPP

// Prototype cell types; these values are not a save-file format
#include <cstdint>

enum class BlockType : std::uint8_t {
    Air = 0,
    Grass = 1,
    Dirt = 2,
    Stone = 3
};

constexpr bool isOpaqueFullCube(BlockType type) {
    return type == BlockType::Grass || type == BlockType::Dirt || type == BlockType::Stone;
}

constexpr const char* blockName(BlockType type) {
    switch (type) {
        case BlockType::Air: return "Air";
        case BlockType::Grass: return "Grass";
        case BlockType::Dirt: return "Dirt";
        case BlockType::Stone: return "Stone";
    }
    return "Unknown";
}

#endif
