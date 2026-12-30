// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Sampler.hpp"
#include "terrain/GeologyFields.hpp"
#include "terrain/NoiseFields.hpp"
#include <algorithm>
namespace studio {
Column column(const Recipe &r, int x, int z) {
    const int shift = (gradientNoise2D(r.seed ^ 0xb91u, x, z, 120) - 32768) * r.bend / 32768;
    const auto f = sampleGeologyFields(r.seed, x, z + shift, true);
    int sum = 0;
    for (auto &o : r.surface)
        if (o.enabled)
            sum += (gradientNoise2D(r.seed ^ (o.id * 0x9e3779b9u), x, z, o.spacing) - 32768) * o.amplitude;
    // Preserve channel elevations. Fade relief back in above the banks.
    const int bank = std::clamp(std::min(f.riverDistance - 10, f.basinDistance - 24), 0, 32);
    int y = f.height + (((f.height - 12) * (r.relief - 100) / 100 + sum / 32768) * bank +
                        (3 - r.depth) * (32 - bank)) /
                           32;
    y = std::clamp(y, -220, 230);
    return {y, geologyWaterHeight(f, y), sum / 32768, f.highlandWeight};
}
BlockType cell(const Recipe &r, Column c, int x, int y, int z) {
    if (y > 256 || y < -256)
        return BlockType::Air;
    if (y > c.height)
        return y <= c.water ? BlockType::Water : BlockType::Air;
    const int d = c.height - y;
    if (d >= r.roof && y > -256) {
        int density = 0;
        for (auto &o : r.caves)
            if (o.enabled && o.amplitude)
                density +=
                    (gradientNoise3D(r.seed ^ 0x4356u ^ (o.id * 0x9e3779b9u), x, y, z, o.spacing) - 32768) *
                    o.amplitude;
        if (density > r.threshold * 32768)
            return BlockType::Air;
    }
    if (d >= 4 || c.height > 125)
        return BlockType::Stone;
    if (c.water > c.height)
        return BlockType::Sand;
    return d ? BlockType::Dirt : BlockType::Grass;
}
} // namespace studio
