// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "HorizonMesh.hpp"
#include "terrain/ViewDistance.hpp"
#include <array>
#include <map>
#include <set>
using HorizonKey=std::array<int,2>;
struct HorizonRequest {HorizonKey key;int step;};
struct HorizonTile {HorizonMesh mesh;std::uint64_t serial=0,preparedRevision=0;std::size_t uploadedBytes=0;};
struct HorizonCache {
 TerrainSettings settings;
 const TerrainRegionSet* source=nullptr;
 std::set<HorizonKey> dirty;
 bool initialized=false,wantVolume=false,volumeMode=false,exactVoxels=false,plannedExactVoxels=false;
 int centerX=0,centerZ=0,radius=DefaultViewChunks,coverage=-1;
 std::uint64_t serial=0,revision=0,editRevision=0,plannedEditRevision=0;
 std::map<HorizonKey,HorizonTile> tiles;
 std::vector<HorizonRequest> queue;
 std::size_t cursor=0;
 std::size_t spareBudget=0, spareBytes=0;
 bool inView(HorizonKey k) const {
  return !initialized || (std::abs(std::int64_t(k[0])-centerX)<=radius && std::abs(std::int64_t(k[1])-centerZ)<=radius);
 }
};
bool requestHorizon(HorizonCache&,const TerrainSettings&,int centerChunkX,int centerChunkZ,int radius);
enum class HorizonProgress {Pending,Ready,Failed};
HorizonProgress advanceHorizon(HorizonCache&,std::size_t tileBudget,double cpuBudgetMilliseconds=2.0);
void invalidateHorizon(HorizonCache&,const GridPosition& block);
std::size_t horizonPayloadBytes(const HorizonCache&);
// Coarse tiles may use spare CPU time; nearby detail and foreground transitions take priority.
std::size_t horizonWorkBudget(const HorizonCache&,bool foregroundBusy=false);

bool commitHorizonMesh(HorizonCache&,HorizonRequest,std::uint64_t revision,HorizonMesh mesh);

// Ready means the requested LOD, representation and source revision, not presence.
int desiredHorizonStep(const HorizonCache&,HorizonKey);
bool horizonTileReady(const HorizonCache&,HorizonKey,bool desiredLod=true);

// Retain finer surface detail for two extra rings; never retain coarser detail near the camera.
int surfaceHorizonStep(int ring,int retainedStep=0);

// Publish a finished compatible tile even if another request was ranked first.
bool commitAvailableHorizonMesh(HorizonCache&,HorizonRequest,std::uint64_t,HorizonMesh);
