// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Study.hpp"
#include <algorithm>
#include <optional>
namespace studio {
namespace {
std::optional<Study> active;
int translate(int a, int b) {
    return int(std::clamp<std::int64_t>(std::int64_t(a) + b, -2000000000, 2000000000));
}
} // namespace
int Study::wx(int x) const { return translate(x, originX); }
int Study::wz(int z) const { return translate(z, originZ); }
bool installStudy(const Recipe &recipe) {
    if (active || !valid(recipe))
        return false;
    int best = INT32_MAX, x0 = 0, z0 = 0;
    // Align the runtime plant lattice to the editor. Keep world origin dry.
    for (int z = -64; z < 64; z += 4)
        for (int x = -64; x < 64; x += 4) {
            int d = x * x + z * z;
            if (d >= best)
                continue;
            auto c = column(recipe, recipe.x + x, recipe.z + z);
            if (c.water == c.height && !c.oak.trunk) {
                best = d;
                x0 = recipe.x + x;
                z0 = recipe.z + z;
            }
        }
    if (best == INT32_MAX)
        return false;
    active.emplace(Study{recipe, x0, z0});
    return true;
}
const Study *study(const TerrainSettings &s) {
    return active && s.profile == (active->recipe.schema>=3?TerrainProfile::GeologyV3:TerrainProfile::GeologyV2) && s.seed == active->recipe.seed &&
                   s.minimumSurfaceY == -220 && s.maximumSurfaceY == 230
               ? &*active
               : nullptr;
}
} // namespace studio
