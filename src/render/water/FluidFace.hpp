// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "world/Fluid.hpp"

// A ceiling cannot cover a top surface that ends below its underside.
// Lava owns the interface only when the two fluids actually touch.
constexpr bool occludesFluidFace(BlockType fluid, BlockType neighbor, unsigned normal, float height) {
    if (normal == 2 && height < 1.0f) return false;
    return isOpaqueFullCube(neighbor) || (isWater(fluid) && neighbor == BlockType::Lava);
}
