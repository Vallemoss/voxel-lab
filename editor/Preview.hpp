// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "terrain/recipe/Sampler.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include <functional>
#include <memory>
namespace studio {
struct Preview {
    static constexpr int extent = 128;
    int side = extent, step = 1;
    Recipe recipe;
    std::vector<Column> columns;
    std::vector<BlockType> blocks;
    HorizonMesh geometry;
    double sampleMs = 0, meshMs = 0;
    int ores[8][16]{};
    int plants = 0, trees = 0;
    int low = 256, high = -256, wet = 0;
    enum class Section { Outside, Rock, Dry, SurfaceWater, Saturated, Perched };
    Section section(int x, int y, int z) const {
        if (x < 0 || z < 0 || x >= side || z >= side || y < -256 || y > 256)
            return Section::Outside;
        const auto& c=columns[x+side*z];
        const auto material=at(x,y,z);
        if(isWater(material)){
            if(y>c.height)return Section::SurfaceWater;
            return c.perched ? Section::Perched : Section::Saturated;
        }
        if(y>c.height)return Section::Outside;
        return material==BlockType::Air ? Section::Dry : Section::Rock;
    }
    BlockType at(int x, int y, int z) const {
        if (x < 0 || z < 0 || x >= side || z >= side || y < -256 || y > 256)
            return BlockType::Air;
        return blocks[x + side * (z + side * (y + 256))];
    }
};
void addHabitatFeatures(Preview &);
using Snapshot = std::shared_ptr<const Preview>;
// Cancellation can be queried concurrently by the row workers.
Snapshot generate(const Recipe &, bool draft = false, const std::function<bool()> &cancel = {},
                  unsigned parallelism = 3);
} // namespace studio
