// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Sampler.hpp"
#include "terrain/Terrain.hpp"
namespace studio {
// Install once at process startup, before the game creates any worker.
bool installStudy(const Recipe &);
struct Study {
    Recipe recipe;
    int originX = 0, originZ = 0;
    int wx(int x) const;
    int wz(int z) const;
    Column sample(int x, int z) const { return column(recipe, wx(x), wz(z)); }
    BlockType block(int x, int y, int z) const { return cell(recipe, sample(x, z), wx(x), y, wz(z)); }
};
const Study *study(const TerrainSettings &);
} // namespace studio
