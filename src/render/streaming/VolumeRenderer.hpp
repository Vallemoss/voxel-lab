// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "render/Renderer.hpp"
#include <span>
#include "terrain/TerrainRegions.hpp"

inline constexpr std::size_t NativeLiveSliceBudget=8;
inline constexpr double NativeLiveBudgetMilliseconds=1.0;
bool updateVolumeRenderer(RendererState&,const TerrainRegionSet&,GridPosition center,const std::array<double,3>& eye,std::size_t meshBudget=2,double cpuBudgetMilliseconds=0);
bool refreshVolumeFluids(RendererState&,const TerrainRegionSet&,std::span<const GridPosition>);
bool refreshVolumeEdit(RendererState&,const TerrainRegionSet&,GridPosition block);
bool publishedVolumeColumn(const RendererState&,HorizonKey);
// Draw selection is separate from native residency and edit readiness.
bool drawNativeColumn(const RendererState&,HorizonKey);
bool volumeWindowReady(const RendererState&,GridPosition center);
void releaseVolumeRenderer(RendererState&);

// Certifies complete native Y coverage, including a legitimately empty column.
bool currentVolumeColumn(const RendererState&,HorizonKey,const TerrainSettings&,const TerrainRegionSet*);
