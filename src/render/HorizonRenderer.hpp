// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/Terrain.hpp"
#include <array>
#include <cstddef>
struct RendererState;struct Frustum;struct RenderCounters;
bool updateHorizonRenderer(RendererState&,const TerrainSettings&,GridPosition detailedCenter,const std::array<double,3>& eye,int radius,std::size_t tileBudget=4,double elapsedSeconds=1.0/60.0);
void drawHorizon(const RendererState&,const Frustum&,RenderCounters&);
void releaseHorizonRenderer(RendererState&);
