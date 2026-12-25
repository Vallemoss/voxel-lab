// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Save.hpp"
std::unique_ptr<TerrainRegionSet> restoreWorldSave(const WorldSave& save) {
    if(!validWorldSave(save))return {};
    auto result=std::make_unique<TerrainRegionSet>(save.settings);
    const int lower=terrainOriginLowerRegion(save.settings);
    for(int y=lower;y<lower+2;++y)for(int z=-1;z<=0;++z)for(int x=-1;x<=0;++x)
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
                if(result->inactive.size()>=TerrainInactiveRegionLimit)return {};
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
