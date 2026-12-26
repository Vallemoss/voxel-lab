// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "LightVolume.hpp"
#include "TerrainVisual.hpp"
#include <glad/gl.h>
#include <map>
struct RendererState;
inline constexpr int RoofSide=129;
// Main-thread owner. Caches column visibility independently from dynamic emission.
class LocalLighting {
 GLuint volumeTexture=0,roofTexture=0;
 std::map<std::array<int,2>,int> roofs;
 GridPosition lastMinimum{},lastRoofMinimum{};
 std::optional<GridPosition> lastHeld;
 bool ready=false;
 int highest(const TerrainRegionSet*,const World&,int x,int z);
public:
 double lastBuildMilliseconds=0;
 std::size_t rebuilds=0,columnReads=0,propagationSteps=0;
 bool update(RendererState&,const World&,const TerrainRegionSet*,std::array<double,3> eye,bool held,bool dirty);
 void release();
};
