// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "render/vegetation/SurfaceFeatures.hpp"
struct WaterfallEffects {
 std::vector<PlantInstance> crests,impacts,spray;
};
WaterfallEffects gatherWaterfallEffects(const World&,const std::array<double,3>& eye,int radius=96,const TerrainRegionSet* source=nullptr);
