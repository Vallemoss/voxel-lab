// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "terrain/recipe/Recipe.hpp"
namespace studio {
class History {
    std::vector<Recipe> past, future;
    Recipe current;

  public:
    explicit History(const Recipe &r) : current(r) {}
    bool record(const Recipe &r) {
        if (!valid(r) || r == current)
            return false;
        if (past.size() == 64)
            past.erase(past.begin());
        past.push_back(current);
        current = r;
        future.clear();
        return true;
    }
    bool undo(Recipe &r) {
        if (past.empty())
            return false;
        future.push_back(current);
        r = current = past.back();
        past.pop_back();
        return true;
    }
    bool redo(Recipe &r) {
        if (future.empty())
            return false;
        past.push_back(current);
        r = current = future.back();
        future.pop_back();
        return true;
    }
};
inline Recipe preset(int i) {
    Recipe r;
    if (i == 1) {
        r.relief = 24;
        r.depth = 1;
        r.surface = {{1, 96, 4}, {2, 24, 1}};
        r.threshold = 32;
    }
    if (i == 2) {
        r.relief = 78;
        r.bend = 64;
        r.depth = 6;
    }
    if (i == 3) {
        r.relief = 158;
        r.z -= 72;
        r.threshold = 16;
        r.roof = 4;
        r.surface = {{1, 92, 15}, {2, 35, 8}, {3, 12, 2}};
    }
    return r;
}
} // namespace studio
