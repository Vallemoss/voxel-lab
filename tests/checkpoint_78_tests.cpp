// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
int main(){
for(auto seed:{0u,1337u,0xffffffffu}){auto settings=terrainPreset(TerrainProfile::Frontier,seed);for(int cx:{-2,0,2})for(int cz:{-2,0,2})for(int cy:{0,1}){Chunk chunk;assert(sampleTerrainChunk(settings,{cx,cy,cz},chunk)==TerrainChunkStatus::Ready);for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){BlockType point;assert(sampleTerrainBlock(settings,{cx*16+x,cy*16+y,cz*16+z},point));assert(getChunkBlock(chunk,x,y,z)==point);}}}
for(int i=0;i<100;++i){DayClock c;c.phase=i/100.0;assert(advanceDayClock(c,1200*1000));assert(std::abs(c.phase-i/100.0)<1e-10);}
Environment e;e.effectsEnabled=true;e.fogEnabled=false;e.lightingEnabled=false;e.skyEnabled=false;
assert(e.effectsEnabled && !e.lightingEnabled && !e.fogEnabled && !e.skyEnabled);
}
