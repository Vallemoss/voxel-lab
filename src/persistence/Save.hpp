// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/TerrainRegions.hpp"
#include <vector>
#include <filesystem>
#include <span>
#include <memory>
#include <optional>
#include "survival/Session.hpp"
#include "survival/GroundItems.hpp"
struct SavedEdit {
    GridPosition position;
    BlockType type = BlockType::Air;
};
struct WorldSave {
    TerrainSettings settings;
    std::vector<SavedEdit> edits;
    std::optional<survival::Session> session{};
    survival::GroundItems ground{};
};
inline constexpr std::size_t SaveEditLimit = 524288;
// Four doubles, two floats, three attributes, flags, two cursors, nine skills,
// 32 storage stacks and 13 equipped stacks (three words each), then checksum.
inline constexpr std::size_t SessionBytes = 4*(8+2+3+1+2+9+45*3+1);
// ID, stack, position and velocity (six doubles), pickup delay.
inline constexpr std::size_t DropBytes=4+12+48+4;
inline constexpr std::size_t GroundBytesLimit=8+DropBytes*survival::DropLimit;
bool validWorldSave(const WorldSave& save);

std::vector<unsigned char> encodeWorldSave(const WorldSave& save);

bool decodeWorldSave(std::span<const unsigned char> bytes, WorldSave& output);

bool writeWorldSave(const std::filesystem::path& path, const WorldSave& save);
bool replaceWorldSave(const std::filesystem::path& path, const WorldSave& expected, const WorldSave& next);
bool readWorldSave(const std::filesystem::path& path, WorldSave& output);

bool captureWorldSave(const TerrainRegionSet& regions, WorldSave& output);

struct TerrainStream;
struct PlayerBody;
bool restorePlayableSave(const WorldSave&,TerrainStream&,PlayerBody&,bool& usedSpawn);
std::unique_ptr<TerrainRegionSet> restoreWorldSave(const WorldSave& save);
