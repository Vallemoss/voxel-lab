// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/World.hpp"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>
inline constexpr int LightSide=33;
inline constexpr std::size_t LightCellCount=LightSide*LightSide*LightSide;
inline constexpr std::array<std::uint8_t,3> TorchEmission{15,14,12};
using LightPixel=std::array<std::uint8_t,4>; // Sky, red, green, blue: levels 0..15.
using LightRead=std::function<BlockQuery(GridPosition)>;
using SkyRead=std::function<int(int,int)>; // Highest opaque cell; INT_MAX means unavailable.
struct LightVolume {
 GridPosition minimum;
 std::vector<LightPixel> cells;
 std::vector<std::uint8_t> blocked; // Separate CPU occupancy; GPU upload marks sky bit 4.
 std::size_t propagationSteps=0;
 LightPixel sample(GridPosition) const;
};
LightVolume buildLightVolume(GridPosition minimum,const LightRead&,const SkyRead&,
 std::optional<GridPosition> held=std::nullopt);
