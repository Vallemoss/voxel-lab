// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cstdint>
#include "Terrain.hpp"
#include "Springs.hpp"
// Controlled endorheic prototype: 8x8 feature cells per independent catchment.
inline constexpr int WatershedCellSize=256,WatershedCatchmentCells=8;
struct WatershedNode {
 std::int64_t cellX=0,cellZ=0,x=0,z=0,parentX=0,parentZ=0;
 int rank=0,waterY=0;
 bool terminal=false;
};
WatershedNode watershedNode(std::uint32_t seed,std::int64_t cellX,std::int64_t cellZ);
struct GeologyFields {
 int height=0,highlandWeight=0,moisture=0,temperature=0,lithology=0,province=0;
 int riverDistance=10000,waterY=0,basinDistance=10000;
 unsigned segmentsEvaluated=0;
 bool drainageCandidate=false, ocean=false;
 int springSize=-1;
 int fallKind=0,fallBase=-300,recess=-300;
 bool sourceZone=false;
 bool lake=false;
 int recharge=0;
 int aquiferTop=-300,aquiferBottom=-300;
 bool fractured=false;
 bool branch=false,perched=false,seep=false,inlet=false,hanging=false;
 int bar=0;
 int bankDistance=10000,coastDistance=10000;
 int sealY=256; // Lower bound of the rock shell around a waterfall.
 bool wetRock=false, springVent=false;
};
GeologyFields sampleGeologyFields(std::uint32_t seed,int x,int z,bool refined=false,bool modern=false,bool coastal=false,bool springs=false,const SpringRules* rules=nullptr,bool legacyFalls=false);
GeologyFields sampleGeologyFields(const TerrainSettings& s,int x,int z);

// Dry columns return their terrain height; standing water exists only in graph valleys/basins.
int geologyWaterHeight(const GeologyFields&,int terrainHeight);
