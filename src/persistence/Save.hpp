// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/TerrainRegions.hpp"
#include <vector>
#include <filesystem>
#include <span>
#include <memory>
struct SavedEdit {
    GridPosition position;
    BlockType type = BlockType::Air;
};
struct WorldSave {
    TerrainSettings settings;
    std::vector<SavedEdit> edits;
};
inline constexpr std::size_t SaveEditLimit = 524288;
bool validWorldSave(const WorldSave& save);

std::vector<unsigned char> encodeWorldSave(const WorldSave& save);

bool decodeWorldSave(std::span<const unsigned char> bytes, WorldSave& output);

bool writeWorldSave(const std::filesystem::path& path, const WorldSave& save);
bool readWorldSave(const std::filesystem::path& path, WorldSave& output);

bool captureWorldSave(const TerrainRegionSet& regions, WorldSave& output);

std::unique_ptr<TerrainRegionSet> restoreWorldSave(const WorldSave& save);
