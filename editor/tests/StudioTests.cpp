// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "terrain/recipe/Recipe.hpp"
#include <fstream>
#include "terrain/recipe/Sampler.hpp"
#include <cassert>
#include <string_view>
#ifdef NDEBUG
#error "Studio tests require assertions"
#endif
#include "Preview.hpp"
#include "Worker.hpp"
#include "History.hpp"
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

    r.name = "Água \"Viva\"";
    r.seed = UINT32_MAX;
    Recipe copy;
    assert(save("test.vls", r) && load("test.vls", copy) && copy == r);
    bad = r;
    bad.caves.push_back(bad.caves.front());
    assert(!save("test.vls", bad));
    assert(load("test.vls", copy) && copy == r);
    std::ofstream("test.vls") << "VLS 2";
    assert(!load("test.vls", copy) && copy == r);
    assert(save("test.vls", r));
    std::ofstream("test.vls", std::ios::app) << "garbage";
    assert(!load("test.vls", copy) && copy == r);
    r = Recipe{};

    auto renamed = r;
    renamed.name = "Sunvale";
    auto flat = r;
    flat.surface.clear();
    flat.caves.clear();
    int changed = 0, holes = 0;
    for (int x = -32; x < 32; x++)
        for (int z = -12; z <= 12; z++) {
            auto c = column(r, x, z);
            assert(c == column(renamed, x, z));
            changed += c.height != column(flat, x, z).height;
            assert(cell(r, c, x, -256, z) == BlockType::Stone);
            for (int y = c.height - 32; y < c.height; ++y) {
                assert(isOpaqueFullCube(cell(flat, c, x, y, z)));
                if (cell(r, c, x, y, z) == BlockType::Air) {
                    ++holes;
                    assert(y <= c.height - r.roof);
                }
            }
        }
    assert(changed && holes);
    assert(!meshExactCells({}, {}).ready);
    auto quick = generate(r, true);
    assert(quick && quick->side == 32 && quick->geometry.indices.size() > 0);
    assert(quick->wet > 0 && quick->high > quick->low);
    assert(!generate(r, false, [] { return true; }));
    Worker worker;
    for (int i = 0; i < 35; ++i) {
        Recipe update = r;
        update.bend = i;
        worker.request(update, i != 0);
    }
    Snapshot latest;
    for (int i = 0; i < 500 && !latest; i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        latest = worker.take();
    }
    assert(latest && latest->recipe.bend == 34 && latest->step == 4);
    History history(r);
    for (int i = 1; i <= 3; i++)
        assert(history.record(preset(i)));
    Recipe edited;
    assert(history.undo(edited) && edited == preset(2));
    assert(history.redo(edited) && edited == preset(3));
    assert(history.undo(edited) && history.record(r) && !history.redo(edited));
    assert(!history.record(bad));
}
