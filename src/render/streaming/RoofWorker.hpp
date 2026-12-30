// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#pragma once
#include "TerrainVisual.hpp"
#include "render/lighting/SkySection.hpp"
#include <memory>
#include <optional>
#include <cstdint>
inline constexpr int RoofWorkerSide=209;
int sampleSkyRoofColumn(const World&,const TerrainRegionSet*,int x,int z);
struct RoofRequest {
 GridPosition anchor{},seedMinimum{};std::uint64_t revision=0;
 std::shared_ptr<const TerrainRegionSet> snapshot;bool procedural=false,reset=false,solveSection=false;
 std::vector<std::array<int,2>> edits;std::vector<int> seed;
};
struct RoofResult {
 GridPosition anchor{};std::uint64_t revision=0;std::vector<int> heights;
 std::optional<SkySection> section;
 bool cancelled=false,failed=false;double milliseconds=0;std::size_t reads=0,cacheColumns=0;
};
// One persistent CPU-only worker; at most one running or completed job.
class RoofWorker {
 struct State;std::unique_ptr<State> state;
public:
 RoofWorker();~RoofWorker();RoofWorker(const RoofWorker&)=delete;
 bool submit(RoofRequest);std::optional<RoofResult> poll();
 void cancel(std::uint64_t);std::size_t outstanding() const;std::size_t remaining() const;
};
