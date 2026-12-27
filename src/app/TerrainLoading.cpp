// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainLoading.hpp"

void TerrainLoading::cancel() noexcept {
    meshes.clear();
    job.reset();
}

bool rebaseTerrainEdit(TerrainLoading& loading,const GridPosition& position,BlockType before,BlockType after) {
    if(!loading.job || loading.job->phase==TerrainTransition::Phase::Snapshot)return true;
    try {
        auto& job=*loading.job;
        const auto address=splitChunkPosition(splitBlockPosition(position).chunk).region;
        const RegionKey key{address.x,address.y,address.z};
        if(auto it=job.next.active.regions.find(key);it!=job.next.active.regions.end()){
            const auto old=getRegionBlock(it->second,position.x,position.y,position.z);
            if(old!=before && old!=after)return false;
            WorldChanges delta;markBlockChanged(delta,position);
            if(!invalidatePreparedMeshes(loading.meshes,delta))return false;
            return setBlock(job.next.active,position.x,position.y,position.z,after);
        }
        for(auto* map:{&job.next.inactive,&job.outgoing}){
            auto it=map->find(key);if(it==map->end())continue;
            const auto old=getRegionBlock(it->second,position.x,position.y,position.z);
            return (old==before||old==after)&&setRegionBlock(it->second,position.x,position.y,position.z,after);
        }
        return false;
    }catch(const std::bad_alloc&){return false;}
}

StreamStatus advanceTerrainLoading(TerrainLoading& loading, TerrainStream& stream, RendererState& renderer,
                                   const PlayerBody& player, LoadingTimings* timings, const CollisionVector& velocity) {
    GridPosition target;
    const auto blockedPrediction=stream.blockedTarget;
    auto request = terrainDestination(stream, player, target);
    if(request==StreamStatus::Stable){
        stream.blockedTarget=blockedPrediction;
        const auto predicted=terrainLookaheadPlayer(stream,player,velocity);
        GridPosition future;
        const auto futureRequest=terrainDestination(stream,predicted,future);
        if(futureRequest==StreamStatus::Preparing||futureRequest==StreamStatus::CacheFull){target=future;request=futureRequest;}
    }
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
    // A prepared prediction may wait for the real body to enter the overlap.
    if (!terrainBodyFits(job.next.active, player)) return StreamStatus::Ready;

    // No draw, simulation tick or allocating operation between these two commits.
    ScopedHostTime timer(timings?&timings->publication:nullptr);
    commitMeshes(renderer, job.next.active, loading.meshes);
    publishTerrain(stream, job);
    loading.job.reset();
    return StreamStatus::Updated;
}
