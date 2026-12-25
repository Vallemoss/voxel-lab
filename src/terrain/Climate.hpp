// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cstdint>
enum class Biome { Meadow, Drylands, Highlands };
struct Climate { int moisture, temperature; Biome biome; };
Climate sampleClimate(std::uint32_t seed,int x,int z);
