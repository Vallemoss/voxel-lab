// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "survival/Inventory.hpp"

using BlockInventory=survival::Inventory;
inline bool collectBrokenBlock(BlockInventory& inventory,BlockType broken){
    return inventory.insert(survival::fresh(survival::collectedItem(broken)));
}
inline bool craftOakPlanks(BlockInventory& inventory){return inventory.craftPlanks();}
