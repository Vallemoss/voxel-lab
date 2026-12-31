// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <thread>

// Reserve CPU time for physics, lighting, native chunks and the GL thread.
inline unsigned exactWorkerCount(){
 const auto cores=std::thread::hardware_concurrency();
 return cores>=6?3u:cores>=4?2u:1u;
}
#include "HorizonCache.hpp"
#include "terrain/TerrainRegions.hpp"
#include <memory>
#include <optional>
struct HorizonBuildRequest {
 HorizonKey key;int step=1;bool volume=false;std::uint64_t revision=0;
 TerrainSettings settings;std::shared_ptr<const TerrainRegionSet> source;
 std::uint64_t editRevision=0;const TerrainRegionSet* owner=nullptr;bool exactVoxels=false;
};
struct HorizonBuildResult {HorizonKey key;int step;std::uint64_t revision;HorizonMesh mesh;double buildMilliseconds=0;TerrainSettings settings{};std::uint64_t editRevision=0;const TerrainRegionSet* owner=nullptr;bool exactVoxels=false;bool volume=false;};
// Bounded CPU workers and shared job slots; each worker owns its generation cache.
class HorizonWorker {
 struct State;std::unique_ptr<State> state;
public:
 explicit HorizonWorker(std::size_t workers=1,std::size_t slots=2);~HorizonWorker();
 std::size_t capacity()const;
 HorizonWorker(const HorizonWorker&)=delete;HorizonWorker& operator=(const HorizonWorker&)=delete;
 bool submit(HorizonBuildRequest);
 std::optional<HorizonBuildResult> poll();
 std::size_t outstanding() const;
 std::size_t discardBefore(std::uint64_t revision);
 std::size_t discardIncompatible(const HorizonCache&,const TerrainRegionSet*);
 std::set<HorizonKey> pendingKeys()const;
};
std::shared_ptr<const TerrainRegionSet> snapshotHorizonSource(const TerrainRegionSet&,HorizonKey,bool retainEmpty=true);

bool horizonResultCompatible(const HorizonBuildResult&,const HorizonCache&,const TerrainRegionSet*);
