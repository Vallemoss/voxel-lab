// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "render/Renderer.hpp"
bool updateWaterEffects(RendererState&,const World&,const std::array<double,3>& eye);
void drawWaterEffects(const RendererState&,const std::array<float,3>& right,RenderCounters&);
void releaseWaterEffects(RendererState&);
