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

#include <bit>
std::vector<unsigned char> encodeWorldSave(const WorldSave& save) {
    if (!validWorldSave(save)) return {};
    std::vector<unsigned char> bytes{'V','L','W','S'};
    auto put=[&](std::uint32_t n){for(int i=0;i<4;++i)bytes.push_back(static_cast<unsigned char>(n>>(i*8)));};
    put(1);put(static_cast<std::uint32_t>(save.settings.profile));put(save.settings.seed);
    put(save.settings.minimumSurfaceY);put(save.settings.maximumSurfaceY);
    put(static_cast<std::uint32_t>(save.edits.size()));
    for (const auto& e:save.edits) {
        put(std::bit_cast<std::uint32_t>(static_cast<std::int32_t>(e.position.x)));
        put(std::bit_cast<std::uint32_t>(static_cast<std::int32_t>(e.position.y)));
        put(std::bit_cast<std::uint32_t>(static_cast<std::int32_t>(e.position.z)));
        bytes.push_back(static_cast<unsigned char>(e.type));
    }
    return bytes;
}
