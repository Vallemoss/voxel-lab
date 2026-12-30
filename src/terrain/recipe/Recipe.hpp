// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include <cstdint>
#include <string>
namespace studio {
struct Recipe {
    static constexpr int schema = 1;
    static constexpr const char *biomeId = "valley-of-springs";
    std::string name = "Vale das Nascentes";
    std::uint32_t seed = 1337;
    int x = 1472, z = -650;
    bool operator==(const Recipe &) const = default;
};
bool valid(const Recipe &);
} // namespace studio
