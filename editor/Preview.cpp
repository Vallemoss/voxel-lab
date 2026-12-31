// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Preview.hpp"
#include <chrono>
#include <thread>
#include <atomic>
#include <algorithm>
namespace studio {
Snapshot generate(const Recipe &r, bool draft, const std::function<bool()> &cancel, unsigned parallelism) {
    if (!valid(r))
        return {};
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    auto out = std::make_shared<Preview>();
    out->recipe = r;
    const int step = out->step = draft ? 4 : 1, n = out->side = Preview::extent / step;
    out->blocks.resize(n * n * 513);
    Recipe sampler = r;

    out->columns.resize(n * n);
    // Partition by Z. Each worker owns complete rows of columns and their voxels.
    unsigned count = std::clamp(parallelism, 1u, 3u);
    std::atomic<bool> aborted = false;
    auto sample = [&](unsigned index) {
        for (int z = n * index / count; z < int(n * (index + 1) / count); z++) {
            if (aborted || (cancel && cancel())) {
                aborted = true;
                return;
            }
            for (int x = 0; x < n; x++) {
                int wx = r.x - Preview::extent / 2 + x * step, wz = r.z - Preview::extent / 2 + z * step;
                const auto c = column(sampler, wx, wz);
                out->columns[x + n * z] = c;
                // During a drag the map and live section still include caves.
                const int stride = draft ? 8 : 1;
                for (int y = c.oak.trunk ? std::max(c.water,c.oak.root+c.oak.trunk+2) : c.water; y >= -256;) {
                    int run = y >= c.height - sampler.roof ? 1 : stride;
                    // Never smear the roof, seam or its floor across a draft run.
                    if (c.aquiferTop!=-300 && y>=c.aquiferBottom-2 && y-run+1<=c.aquiferTop+2)
                        run=1;
                    auto t = cell(sampler, c, wx, y, wz);
                    for (int dy = 0; dy < run && y - dy >= -256; dy++)
                        out->blocks[x + n * (z + n * (y - dy + 256))] =
                            y - dy == -256 ? BlockType::Stone : t;
                    y -= run;
                }
            }
        }
    };
    {
        std::vector<std::jthread> helpers;
        for (unsigned i = 1; i < count; ++i)
            helpers.emplace_back(sample, i);
        sample(0);
    }
    if (aborted)
        return {};
    for (auto c : out->columns) {
        out->low = std::min(out->low, c.height);
        out->high = std::max(out->high, c.height);
        out->wet += c.water > c.height;
    }
    if(!draft && r.schema>=4){
        for(std::size_t i=0;i<out->blocks.size();++i){
            auto b=out->blocks[i];
            if(isOre(b))++out->ores[int(b)-int(BlockType::CoalOre)][i/(n*n*32)];
        }
    }
    auto sampled = Clock::now();
    out->sampleMs = std::chrono::duration<double, std::milli>(sampled - start).count();
    auto &g = out->geometry;
    // Build into disjoint slots. Merge in row-major order regardless of completion order.
    const int tiles = n / 16;
    std::vector<HorizonMesh> parts(tiles * tiles);
    std::atomic<std::size_t> vertexCount{0};
    std::atomic<int> next{0};
    auto meshPart = [&] {
        try {
            std::vector<BlockType> chunk(18 * 18 * 515);
            for (int slot = next++; slot < tiles * tiles; slot = next++) {
                if (aborted || (cancel && cancel())) {
                    aborted = true;
                    return;
                }
                const int x = slot % tiles * 16, z = slot / tiles * 16;
                for (int j = -256; j <= 256; j++)
                    for (int k = -1; k <= 16; k++)
                        for (int i = -1; i <= 16; i++)
                            chunk[i + 1 + 18 * (k + 1 + 18 * (j + 257))] = out->at(x + i, j, z + k);
                auto m = meshExactCells({}, chunk);
                if (!m.ready || (vertexCount += m.vertices.size()) > 4'000'000) {
                    aborted = true;
                    return;
                }
                parts[slot] = std::move(m);
            }
        } catch (const std::exception &) {
            aborted = true;
        }
    };
    {
        std::vector<std::jthread> helpers;
        for (unsigned i = 1; i < count; ++i)
            helpers.emplace_back(meshPart);
        meshPart();
    }
    if (aborted)
        return {};
    g.vertices.reserve(vertexCount + 16384);
    g.indices.reserve(vertexCount * 3 / 2 + 24576);
    for (int slot = 0; slot < tiles * tiles; ++slot) {
        if (cancel && cancel())
            return {};
        const int x = slot % tiles * 16, z = slot / tiles * 16;
        auto m = std::move(parts[slot]);
        const auto base = std::uint32_t(g.vertices.size());
        for (auto v : m.vertices) {
            v.x = (v.x + x + .5f) * step - .5f;
            v.z = (v.z + z + .5f) * step - .5f;
            g.vertices.push_back(v);
        }
        for (auto i : m.indices)
            g.indices.push_back(base + i);
    }
    addHabitatFeatures(*out);
    out->meshMs = std::chrono::duration<double, std::milli>(Clock::now() - sampled).count();
    g.ready = true;
    return out;
}
} // namespace studio
