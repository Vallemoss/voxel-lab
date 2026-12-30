// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "TerrainVisual.hpp"
#include "render/water/FluidSurface.hpp"
#include <memory>
struct NativeBuildRequest {
 std::array<int,2> column{};
 std::uint64_t revision=0;
 std::shared_ptr<const TerrainRegionSet> source;
 bool meshes=false;
 TerrainVisualCache cache{};
};
struct NativeSlice {ChunkMeshData opaque;FluidMeshData fluid;};
struct NativeBuildResult {
 std::array<int,2> column{};
 std::uint64_t revision=0;
 TerrainVisualCache cache{};
 std::vector<NativeSlice> slices;
 bool ready=false;
 double milliseconds=0;
};
// One CPU job/result in total. Only the main thread owns GL resources.
class NativeWorker {
 struct State;std::unique_ptr<State> state;
public:
 NativeWorker();~NativeWorker();
 NativeWorker(const NativeWorker&)=delete;
 NativeWorker& operator=(const NativeWorker&)=delete;
 bool submit(NativeBuildRequest);
 std::optional<NativeBuildResult> poll();
 bool outstanding() const;
};
