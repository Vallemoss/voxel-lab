// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Save.hpp"
#include <array>
bool validWorldSave(const WorldSave& save) {
    if (!validTerrainSettings(save.settings) || save.edits.size()>SaveEditLimit) return false;
    std::array<int,3> previous{};
    bool first=true;
    for (const auto& e:save.edits) {
        if (e.type!=BlockType::Air && !isOpaqueFullCube(e.type)) return false;
        const std::array<int,3> key{e.position.x,e.position.y,e.position.z};
        if (!first && key<=previous) return false;
        previous=key;first=false;
    }
    return true;
}
