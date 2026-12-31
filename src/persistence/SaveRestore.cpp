// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <algorithm>

namespace {
GridPosition windowCenter(const WorldSave& save){
    if(!save.session)return {0,terrainOriginLowerRegion(save.settings),0};
    const auto& feet=save.session->feet;
    const auto axis=[](double v){return int(std::round((v+.5)/TerrainRegionSide));};
    const int y=hasSignedTerrain(save.settings.profile)?std::clamp(axis(feet[1])-1,-8,7):0;
    return {axis(feet[0]),y,axis(feet[2])};
}
}
std::unique_ptr<TerrainRegionSet> restoreWorldSave(const WorldSave& save) {
    if(!validWorldSave(save))return {};
    auto result=std::make_unique<TerrainRegionSet>(save.settings);
    const auto center=windowCenter(save);
    for(int y=center.y;y<=center.y+1;++y)
    for(int z=center.z-1;z<=center.z;++z)
    for(int x=center.x-1;x<=center.x;++x)
        if(activateTerrainRegion(*result,{x,y,z})!=TerrainRegionStatus::Generated)return {};
    for(const auto& edit:save.edits){
        const auto address=splitChunkPosition(splitBlockPosition(edit.position).chunk);
        const RegionKey key{address.region.x,address.region.y,address.region.z};
        auto active=result->active.regions.find(key);
        Region* target=nullptr;
        if(active!=result->active.regions.end())target=&active->second;
        else {
            auto cached=result->inactive.find(key);
            if(cached==result->inactive.end()){
                if(result->inactive.size()>=result->inactiveLimit)return {};
                TerrainRegionSet single(save.settings);
                if(activateTerrainRegion(single,address.region)!=TerrainRegionStatus::Generated)return {};
                auto node=single.active.regions.extract(key);
                cached=result->inactive.insert(std::move(node)).position;
            }
            target=&cached->second;
        }
        if(!setRegionBlock(*target,edit.position.x,edit.position.y,edit.position.z,edit.type))return {};
    }
    markAllChunksChanged(result->active);return result;
}

bool restorePlayableSave(const WorldSave& save,TerrainStream& stream,PlayerBody& player,bool& usedSpawn){
    auto restored=restoreWorldSave(save);
    if(!restored)return false;
    TerrainStream next(save.settings);
    const auto& settings=stream.regions.settings;
    if(settings.profile!=save.settings.profile||settings.seed!=save.settings.seed||
       settings.minimumSurfaceY!=save.settings.minimumSurfaceY||
       settings.maximumSurfaceY!=save.settings.maximumSurfaceY)return false;
    auto exchange=[](TerrainRegionSet& a,TerrainRegionSet& b){
        a.active.regions.swap(b.active.regions);
        a.active.changes.chunks.swap(b.active.changes.chunks);
        a.inactive.swap(b.inactive);
    };
    exchange(next.regions,*restored);
    next.center=windowCenter(save);
    PlayerBody body;
    if(save.session)body.feet=save.session->feet;
    // Only test clearance after generation and all stored edits are present.
    const bool fallback=!save.session||!terrainBodyFits(next.regions.active,body);
    if(fallback && resetTerrainStream(next,body)!=StreamStatus::Updated)return false;
    exchange(stream.regions,next.regions);
    stream.center=next.center;
    stream.blockedTarget.reset();
    player=body;
    usedSpawn=fallback;
    return true;
}
