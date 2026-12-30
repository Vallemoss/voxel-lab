// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "terrain/recipe/Recipe.hpp"
#include <cassert>
#include <string_view>
#ifdef NDEBUG
#error "Studio tests require assertions"
#endif
using namespace studio;
int main() {
    Recipe r;
    assert(valid(r));
    r.name = "Planície do Luar";
    assert(valid(r) && std::string_view(r.biomeId) == "valley-of-springs");
    auto bad = r;
    bad.name = "  ";
    assert(!valid(bad));
    bad = r;
    bad.x = -1000001;
    assert(!valid(bad));
}
