// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Terrain.hpp"
#include "BiomeFields.hpp"

enum class SurfaceFeature {Grassland,Hillside,DrySwale,RockOutcrop,RockySlope,CaveEntrance,RiverChannel,TerminalBasin,Ocean};
struct SurfaceSurvey {
 bool supported=false;
 BiomeFields fields{};
 int height=0,slope=0,waterHeight=0;
 BlockType surface=BlockType::Air;
 SurfaceFeature feature=SurfaceFeature::Grassland;
};
// Generator diagnostics, not a query of player edits or stored collision data.
SurfaceSurvey inspectSurface(const TerrainSettings&,int x,int z);
const char* surfaceFeatureName(SurfaceFeature);
