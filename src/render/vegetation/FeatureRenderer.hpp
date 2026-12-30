// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "render/Renderer.hpp"
bool updateSurfaceFeatures(RendererState&,const TerrainRegionSet&,const std::array<double,3>& eye);
void drawSurfaceFeatures(const RendererState&,RenderCounters&);
bool uploadFeaturePrototype(PlantGpu&,const PlantGeometry&);
void releaseFeaturePrototype(PlantGpu&);
void releaseSurfaceFeatures(RendererState&);

// Retains buffer capacity and skips byte-identical instance lists.
bool uploadFeatureInstances(PlantGpu&,const std::vector<PlantInstance>&);
