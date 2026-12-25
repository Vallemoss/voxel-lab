// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "HorizonMesh.hpp"
#include "terrain/ViewDistance.hpp"
#include <array>
#include <map>
using HorizonKey=std::array<int,2>;
struct HorizonRequest {HorizonKey key;int step;};
struct HorizonTile {HorizonMesh mesh;std::uint64_t serial=0;};
struct HorizonCache {
 TerrainSettings settings;
 bool initialized=false;
 int centerX=0,centerZ=0,radius=DefaultViewChunks,coverage=-1;
 std::uint64_t serial=0;
 std::map<HorizonKey,HorizonTile> tiles;
 std::vector<HorizonRequest> queue;
 std::size_t cursor=0;
};
bool requestHorizon(HorizonCache&,const TerrainSettings&,int centerChunkX,int centerChunkZ,int radius);
enum class HorizonProgress {Pending,Ready,Failed};
HorizonProgress advanceHorizon(HorizonCache&,std::size_t tileBudget);
std::size_t horizonPayloadBytes(const HorizonCache&);
