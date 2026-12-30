// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include <cstdint>
#include <string>
#include <filesystem>
#include <vector>
namespace studio {
struct Octave {
    int id, spacing, amplitude;
    bool enabled = true;
    bool operator==(const Octave &) const = default;
};
struct Recipe {
    static constexpr int schema = 1;
    static constexpr const char *biomeId = "valley-of-springs";
    std::string name = "Vale das Nascentes";
    std::uint32_t seed = 1337;
    int x = 1472, z = -650;
    int relief = 100, bend = 0, depth = 3, threshold = 22, roof = 6;
    std::vector<Octave> surface = {{1, 64, 8}, {2, 24, 3}}, caves = {{1, 28, 85}, {2, 12, 15}};
    bool operator==(const Recipe &) const = default;
};
bool save(const std::filesystem::path &, const Recipe &);
bool load(const std::filesystem::path &, Recipe &);
bool valid(const Recipe &);
} // namespace studio
