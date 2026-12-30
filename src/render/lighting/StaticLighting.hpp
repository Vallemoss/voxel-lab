// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "LightVolume.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include "render/torch/TorchGeometry.hpp"
#include <glad/gl.h>
#include <algorithm>
#include <map>
#include <set>
struct RendererState;
inline constexpr int StaticLightIndexSide=69;
inline constexpr std::size_t StaticLightSourceLimit=64,StaticLightPageLimit=512;
struct StaticLightingStats {
 std::size_t knownSources=0,selectedSources=0,catalogCandidates=0,catalogDrops=0,unsupportedSources=0,sourceOverflow=0,outsideWindow=0,pendingSources=0,pendingPages=0;
 std::size_t pages=0,pageOverflow=0,pageCapacity=0,sourceBuilds=0,pageUploads=0,sourceEvictions=0,pageEvictions=0,scannedCells=0,composedCells=0;
 std::size_t cpuPayloadBytes=0,gpuPayloadBytes=0;
 double discoveryMilliseconds=0,buildMilliseconds=0,pageMilliseconds=0;
};
class StaticLighting {
 struct Source {TorchInstance torch;std::optional<LightVolume> field;std::set<ChunkKey> pageKeys;};
 struct Catalog {const Region* identity=nullptr;std::vector<TorchInstance> torches;std::size_t count=0,unsupported=0;};
 struct Page {std::array<LightPixel,ChunkCellCount> cells{};int slot=0;bool ready=false;};
 std::map<RegionKey,Catalog> catalog;
 std::map<ChunkKey,Source> sources;
 std::map<ChunkKey,Page> pages;
 std::set<RegionKey> editedRegions;
 std::set<ChunkKey> dirtyPages;
 std::vector<TorchInstance> selected;
 const World* worldIdentity=nullptr;const TerrainRegionSet* sourceIdentity=nullptr;
 std::optional<TerrainSettings> settings;
 std::optional<ChunkKey> eyeChunk;
 GLuint pageTexture=0,indexTexture=0;int pageCapacity=0;
 bool mappingDirty=true,resetNeeded=true;
 std::size_t requestedPageLimit=StaticLightPageLimit;
 void touch(const LightVolume&);
 bool initializeTextures();
public:
 explicit StaticLighting(std::size_t pageLimit=StaticLightPageLimit):requestedPageLimit(std::min(pageLimit,StaticLightPageLimit)){}
 StaticLightingStats stats;
 std::size_t sceneRevision=0;
 bool update(RendererState&,const World&,const TerrainRegionSet*,std::array<double,3> eye,std::size_t sourceBudget=1,double milliseconds=2);
 void invalidate(GridPosition);
 void invalidateAll(){resetNeeded=true;}
 const std::vector<TorchInstance>& torches()const{return selected;}
 LightPixel sample(GridPosition)const;
 void release();
};
