// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cstdint>
enum class SurfaceBiome {Plains,Highlands};
enum class BiomeMode {Natural,Plains,Highlands};
struct BiomeFields {
 SurfaceBiome biome=SurfaceBiome::Plains;
 int highlandWeight=0,height=0,temperature=0,moisture=0,outcropHeight=0;
 bool drySwale=false,entranceCandidate=false;
};
BiomeFields sampleBiomeFields(std::uint32_t seed,int x,int z,BiomeMode mode=BiomeMode::Natural);
const char* surfaceBiomeName(SurfaceBiome);
