// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include <cstdint>
#include <string>
#include <filesystem>
#include <vector>
#include <array>
#include "terrain/Springs.hpp"
namespace studio {
struct Octave {
    int id, spacing, amplitude;
    bool enabled = true;
    bool operator==(const Octave &) const = default;
};
struct Deposit {
    int low=-253, high=80, veins=4, size=3, fill=80;
    bool enabled=true;
    bool operator==(const Deposit&) const = default;
};
inline constexpr const char* OreNames[]={"Coal","Copper","Iron","Silver","Gold","Emerald","Diamond","Platinum"};
struct Habitat {
    std::string label;
    int lift = 0, soil = 4, cover = 0, canopy = 0;
    bool enabled = true;
    bool ores=true;
    std::array<Deposit,8> deposits={{
        {-253,110,9},{-253,80,8},{-253,65,8},{-253,16,5},
        {-253,-16,4},{-253,-48,3},{-253,-88,2},{-253,-120,1}}};
    bool operator==(const Habitat &) const = default;
};
struct Recipe {
    int schema = 3;
    SpringRules springs=WatershedSprings;
    static constexpr const char *biomeId = "valley-of-springs";
    std::string name = "Vale das Nascentes";
    std::uint32_t seed = 1337;
    int x = 1472, z = -650;
    int relief = 100, bend = 0, depth = 3, threshold = 22, roof = 6;
    std::vector<Octave> surface = {{1, 64, 8}, {2, 24, 3}}, caves = {{1, 28, 85}, {2, 12, 15}};
    std::array<Habitat, 3> zones = {
        {{"Planície", 0, 4, 42, 12}, {"Vale fluvial", 0, 5, 55, 20}, {"Montanha", 0, 3, 15, 5}}};
    int temperature = 0, moisture = 0, continental = 0;
    std::array<int, 3> curve = {0, 0, 0};
    int erosion = 0, rock = 125, arch = 0, lake = 14, width = 14;
    bool operator==(const Recipe &) const = default;
};
bool save(const std::filesystem::path &, const Recipe &);
bool load(const std::filesystem::path &, Recipe &);
bool valid(const Recipe &);
} // namespace studio
