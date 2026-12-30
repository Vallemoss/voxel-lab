// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Preview.hpp"
#include <iostream>
#include <array>
using namespace studio;
int main() {
    std::cout << "round,workers,stride,sample_ms,mesh_ms,triangles,low,high,wet,checksum\n";
    std::array<std::uint64_t, 2> hashes{};
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 3; j++) {
            int mode = i % 2 ? 2 - j : j;
            unsigned workers = mode == 2 ? 3 : 1;
            auto p = generate(Recipe{}, mode == 0, {}, workers);
            if (!p || !p->geometry.ready)
                return 1;
            std::uint64_t hash = 14695981039346656037ull;
            for (auto b : p->blocks)
                hash = (hash ^ unsigned(b)) * 1099511628211ull;
            int k = mode ? 1 : 0;
            if (hashes[k] && hashes[k] != hash)
                return 2;
            hashes[k] = hash;
            std::cout << i << ',' << workers << ',' << p->step << ',' << p->sampleMs << ',' << p->meshMs
                      << ',' << p->geometry.indices.size() / 3 << ',' << p->low << ',' << p->high << ','
                      << p->wet << ',' << hash << '\n';
        }
}
