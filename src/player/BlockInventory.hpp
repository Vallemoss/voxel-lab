// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Block.hpp"
#include <array>
#include <cstdint>
#include <limits>
// Session-local prototype collection. Creative placement remains unlimited.
struct BlockInventory {std::array<std::uint32_t,BlockTypeCount> counts{};};
inline bool collectBrokenBlock(BlockInventory& inventory,BlockType broken) {
 auto drop=brokenBlockDrop(broken);if(drop==BlockType::Air)return false;
 auto& count=inventory.counts[static_cast<unsigned>(drop)];if(count==std::numeric_limits<std::uint32_t>::max())return false;
 ++count;return true;
}
inline bool craftOakPlanks(BlockInventory& inventory) {
 auto& logs=inventory.counts[static_cast<unsigned>(BlockType::OakLog)];
 auto& planks=inventory.counts[static_cast<unsigned>(BlockType::OakPlanks)];
 if(!logs||planks>std::numeric_limits<std::uint32_t>::max()-4)return false;
 --logs;planks+=4;return true;
}
