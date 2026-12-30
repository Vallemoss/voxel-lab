// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "render/Renderer.hpp"
#include "render/geometry/Frustum.hpp"
#include "FluidSurface.hpp"
bool uploadFluidMesh(GpuFluidMesh&,const FluidMeshData&);
void releaseFluidMesh(GpuFluidMesh&);
void setFluidAnimations(const RendererState&);
void drawFluids(const RendererState&,const std::array<float,3>& eye,const Frustum&,RenderCounters&);
