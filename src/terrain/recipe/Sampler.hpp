// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Recipe.hpp"
#include "world/Block.hpp"
namespace studio {
struct Column {
    int height, water, noise, mountain;
    bool operator==(const Column &) const = default;
};
Column column(const Recipe &, int x, int z);
BlockType cell(const Recipe &, Column, int x, int y, int z);
} // namespace studio
