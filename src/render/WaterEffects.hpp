// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "SurfaceFeatures.hpp"
std::vector<PlantInstance> gatherWaterImpacts(const World&,const std::array<double,3>& eye,int radius=24);
