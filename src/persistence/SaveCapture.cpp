// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Save.hpp"
#include <algorithm>
bool captureWorldSave(const TerrainRegionSet& regions,WorldSave& output) {
    if(regions.active.regions.size()>WorldRegionLimit || regions.inactive.size()>TerrainInactiveRegionLimit)return false;
    WorldSave next;next.settings=regions.settings;
    for(const auto* map:{&regions.active.regions,&regions.inactive})
        for(const auto& [key,region]:*map) {
            if(key!=RegionKey{region.position.x,region.position.y,region.position.z})return false;
            if(map==&regions.inactive && regions.active.regions.contains(key))return false;
            for(int cy=0;cy<RegionHeight;++cy)for(int cz=0;cz<RegionDepth;++cz)for(int cx=0;cx<RegionWidth;++cx){
                const auto coord=[](int r,int c){return std::int64_t(r)*2+c;};
                auto xx=coord(key[0],cx),yy=coord(key[1],cy),zz=coord(key[2],cz);
                constexpr auto lo=std::numeric_limits<int>::min(),hi=std::numeric_limits<int>::max();
                if(xx<lo || xx>hi || yy<lo || yy>hi || zz<lo || zz>hi)return false;
                GridPosition chunk{int(xx),int(yy),int(zz)};Chunk original;
                if(sampleTerrainChunk(regions.settings,chunk,original)!=TerrainChunkStatus::Ready)return false;
                const auto& current=region.chunks[cx+2*(cz+2*cy)];
                for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
                    const int i=x+16*(z+16*y);
                    if(current.blocks[i]!=original.blocks[i])
                        next.edits.push_back({{chunk.x*16+x,chunk.y*16+y,chunk.z*16+z},current.blocks[i]});
                }
            }
        }
    std::sort(next.edits.begin(),next.edits.end(),[](auto& a,auto& b){return RegionKey{a.position.x,a.position.y,a.position.z}<RegionKey{b.position.x,b.position.y,b.position.z};});
    if(!validWorldSave(next))return false;
    output=std::move(next);return true;
}
