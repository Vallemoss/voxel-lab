// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Preview.hpp"
#include <array>
namespace studio {
namespace {
using Point = std::array<float, 3>;
void face(HorizonMesh &g, std::array<Point, 4> p, unsigned layer, unsigned normal, bool two = false) {
    auto first = std::uint32_t(g.vertices.size());
    for (int i = 0; i < 4; i++)
        g.vertices.push_back({p[i][0], p[i][1], p[i][2], float(i == 1 || i == 2), float(i >= 2),
                              normal | (layer << 3) | (15u << 11)});
    for (auto i : {0, 1, 2, 2, 3, 0})
        g.indices.push_back(first + i);
    if (two)
        for (auto i : {0, 2, 1, 2, 0, 3})
            g.indices.push_back(first + i);
}
void box(HorizonMesh &g, float x, float y, float z, float radius, float height, unsigned layer) {
    float a = x - radius, b = x + radius, c = z - radius, d = z + radius, h = y + height;
    face(g, {Point{b, y, d}, Point{b, y, c}, Point{b, h, c}, Point{b, h, d}}, layer, 0);
    face(g, {Point{a, y, c}, Point{a, y, d}, Point{a, h, d}, Point{a, h, c}}, layer, 1);
    face(g, {Point{a, h, d}, Point{b, h, d}, Point{b, h, c}, Point{a, h, c}}, layer, 2);
    face(g, {Point{a, y, c}, Point{b, y, c}, Point{b, y, d}, Point{a, y, d}}, layer, 3);
    face(g, {Point{a, y, d}, Point{b, y, d}, Point{b, h, d}, Point{a, h, d}}, layer, 4);
    face(g, {Point{b, y, c}, Point{a, y, c}, Point{a, h, c}, Point{b, h, c}}, layer, 5);
}
} // namespace
void addHabitatFeatures(Preview &p) {
    const auto &r = p.recipe;
    auto &g = p.geometry;
    if(r.schema>=3){
        for(int z=0;z<128;++z)for(int x=0;x<128;++x){
            const int wx=r.x+x-64,wz=r.z+z-64;
            auto c=p.step==1?p.columns[x+p.side*z]:column(r,wx,wz);
            if(c.oak.trunk && !c.oak.dx && !c.oak.dz)++p.trees;
        }
    }
    // One candidate per four-block cell. Use the same world positions at both resolutions.
    for (int z = 0; z < 128; z += 4)
        for (int x = 0; x < 128; x += 4) {
            auto c = p.columns[x / p.step + p.side * (z / p.step)];
            int wx = r.x + x - 64, wz = r.z + z - 64;
            const int kind = plantKind(r, c, wx, wz);
            if (kind < 0)
                continue;
            float y = c.height + .5f;
            if (kind == 5) {
                ++p.trees;
                box(g, x, y, z, .36f, 4, 6);
                box(g, x, y + 3.9f, z, 1.65f, 1.8f, 1);
                box(g, x, y + 5.7f, z, 1.1f, 1.f, 1);
                continue;
            }
            ++p.plants;
            for (int i = 0; i < (kind == 1 ? 2 : 1); ++i) {
                unsigned tile = kind == 0 ? 16 : kind == 1 ? 17 + i : 17 + kind;
                float a = y + i, b = a + 1;
                face(g,
                     {Point{x - .5f, a, float(z)}, Point{x + .5f, a, float(z)}, Point{x + .5f, b, float(z)},
                      Point{x - .5f, b, float(z)}},
                     tile, 4, true);
                face(g,
                     {Point{float(x), a, z + .5f}, Point{float(x), a, z - .5f}, Point{float(x), b, z - .5f},
                      Point{float(x), b, z + .5f}},
                     tile, 0, true);
            }
        }
}
} // namespace studio
