// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "BiomeFields.hpp"
#include <cstdint>
struct LandscapeFields {
 int continentalness=0,erosion=0,ridge=0,temperature=0,moisture=0,riverDistance=0;
 int height=0,highlandWeight=0;
 bool ocean=false,river=false;
};
// Separate landform and climate from later voxel density, material and prop rules.
LandscapeFields sampleLandscapeFields(std::uint32_t seed,int x,int z,BiomeMode mode=BiomeMode::Natural);
