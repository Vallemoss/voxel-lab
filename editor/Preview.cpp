// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Preview.hpp"
#include <chrono>
#include <algorithm>
namespace studio {
Snapshot generate(const Recipe &r, bool draft, const std::function<bool()> &cancel) {
    if (!valid(r))
        return {};
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    auto out = std::make_shared<Preview>();
    out->recipe = r;
    const int step = out->step = draft ? 4 : 1, n = out->side = Preview::extent / step;
    out->blocks.resize(n * n * 513);
    Recipe sampler = r;
    if (draft)
        sampler.caves.clear();
    for (int z = 0; z < n; z++) {
        if (cancel && cancel())
            return {};
        for (int x = 0; x < n; x++) {
            int wx = r.x - Preview::extent / 2 + x * step, wz = r.z - Preview::extent / 2 + z * step;
            const auto c = column(sampler, wx, wz);
            out->columns.push_back(c);
            out->low = std::min(out->low, c.height);
            out->high = std::max(out->high, c.height);
            out->wet += c.water > c.height;
            for (int y = -256; y <= c.water; y++)
                out->blocks[x + n * (z + n * (y + 256))] = cell(sampler, c, wx, y, wz);
        }
    }
    auto sampled = Clock::now();
    out->sampleMs = std::chrono::duration<double, std::milli>(sampled - start).count();
    auto &g = out->geometry;
    std::vector<BlockType> chunk(18 * 18 * 515);
    for (int z = 0; z < n; z += 16)
        for (int x = 0; x < n; x += 16) {
            if (cancel && cancel())
                return {};
            for (int j = -256; j <= 256; j++)
                for (int k = -1; k <= 16; k++)
                    for (int i = -1; i <= 16; i++)
                        chunk[i + 1 + 18 * (k + 1 + 18 * (j + 257))] = out->at(x + i, j, z + k);
            auto m = meshExactCells({}, chunk);
            if (!m.ready)
                return {};
            const auto base = std::uint32_t(g.vertices.size());
            for (auto v : m.vertices) {
                v.x = (v.x + x + .5f) * step - .5f;
                v.z = (v.z + z + .5f) * step - .5f;
                g.vertices.push_back(v);
            }
            for (auto i : m.indices)
                g.indices.push_back(base + i);
        }
    out->meshMs = std::chrono::duration<double, std::milli>(Clock::now() - sampled).count();
    g.ready = true;
    return out;
}
} // namespace studio
