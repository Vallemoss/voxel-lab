// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Recipe.hpp"
#include "terrain/Oak.hpp"
#include "world/Block.hpp"
namespace studio {
struct Column {
    int height, water, noise, mountain;
    int soil = 4;
    int heat = 0, humidity = 0, inland = 0, zone = 0;
    std::array<int, 3> weights{};
    OakColumn oak{};
    int bar=0;
    int recharge=-1;
    bool seep=false, inlet=false, branch=false;
    bool perched=false;
    int aquiferTop=-300,aquiferBottom=-300;
    bool lake=false, fractured=false;
    bool vent=false, wetRock=false;
    int fallBase=-300,recess=-300,sealY=256;
    bool operator==(const Column &) const = default;
};
Column column(const Recipe &, int x, int z);
int plantKind(const Recipe &, Column, int x, int z);
BlockType cell(const Recipe &, Column, int x, int y, int z);
} // namespace studio
