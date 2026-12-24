// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainLoading.hpp"

void TerrainLoading::cancel() noexcept {
    meshes.clear();
    job.reset();
}

StreamStatus advanceTerrainLoading(TerrainLoading& loading, TerrainStream& stream, RendererState& renderer,
                                   const PlayerBody& player, LoadingTimings* timings) {
    GridPosition target;
    const auto request = terrainDestination(stream, player, target);
    if (request != StreamStatus::Preparing || !stream.regions.active.changes.chunks.empty()) {
        if (loading.job) {
            loading.cancel();
        }
        return request == StreamStatus::Preparing ? StreamStatus::PendingWorkLimit : request;
    }
    if (loading.job && !samePosition(loading.job->target, target)) {
        loading.cancel();
    }
    if (!loading.job) {
        loading.job.emplace(stream, target);
    }
    auto& job = *loading.job;
    if (job.phase != TerrainTransition::Phase::Complete) {
        ScopedHostTime timer(timings?&timings->terrainStep:nullptr);
        const auto result = prepareTerrainStep(stream, job,timings?&timings->generation:nullptr);
        if (result == StreamStatus::CacheFull) {
            stream.blockedTarget = target;
        }
        if (result != StreamStatus::Preparing && result != StreamStatus::Ready) {
            loading.cancel();
        }
        return result;
    }

    // Only the candidate sees partial uploads. Drawing and collision still use the old window.
    const auto progress =
        prepareMeshes(renderer, job.next.active, loading.meshes, TerrainMeshBudget, TerrainKeyBudget,timings);
    if (progress == MeshProgress::Pending) {
        return StreamStatus::Ready;
    }
    if (progress == MeshProgress::Failed) {
        loading.cancel();
        return StreamStatus::MeshFailed;
    }
    if (!terrainBodyFits(job.next.active, player)) {
        loading.cancel();
        return StreamStatus::UnsafePlayer;
    }

    // No draw, simulation tick or allocating operation between these two commits.
    ScopedHostTime timer(timings?&timings->publication:nullptr);
    commitMeshes(renderer, job.next.active, loading.meshes);
    publishTerrain(stream, job);
    loading.job.reset();
    return StreamStatus::Updated;
}
