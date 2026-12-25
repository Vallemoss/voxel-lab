// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::legacy_frontier {
int run(){
auto s=terrainPreset(TerrainProfile::FrontierLegacy,1337);assert(validTerrainSettings(s));
for(int cz=-3;cz<3;++cz)for(int cx=-3;cx<3;++cx)for(int cy=0;cy<2;++cy){
Chunk chunk;assert(sampleTerrainChunk(s,{cx,cy,cz},chunk)==TerrainChunkStatus::Ready);
for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
BlockType value;assert(sampleTerrainBlock(s,{cx*16+x,cy*16+y,cz*16+z},value));
assert(getChunkBlock(chunk,x,y,z)==value);
}}
TerrainStream stream(s);PlayerBody body;assert(resetTerrainStream(stream,body)==StreamStatus::Updated);
WorldSave saved;assert(captureWorldSave(stream.regions,saved));assert(saved.edits.empty());
auto encoded=encodeWorldSave(saved);WorldSave decoded;assert(decodeWorldSave(encoded,decoded));
assert(decoded.settings.profile==TerrainProfile::FrontierLegacy);
auto loaded=restoreWorldSave(decoded);assert(loaded && countBlocks(loaded->active)==countBlocks(stream.regions.active));
return 0;
}
const bool registered=test_harness::add("legacy_frontier",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::soil_coverage {
int run(){
static_assert(static_cast<int>(BlockType::Stone)==3);
auto s=terrainPreset(TerrainProfile::Frontier,1337);int rock=0,total=0;
for(int z=-32;z<32;++z)for(int x=-32;x<32;++x){
 int h;assert(sampleTerrainHeight(s,x,z,h));
 auto top=terrainLayer(s,{x,h,z},h);
 if(top!=BlockType::Air){++total;rock+=top==BlockType::Stone;}
 for(int y=std::max(0,h-3);y<h;++y){auto b=terrainLayer(s,{x,y,z},h);assert(b!=BlockType::Stone);}
}
assert(total>1000 && rock<total/5);
TerrainStream stream(s);PlayerBody p;assert(resetTerrainStream(stream,p)==StreamStatus::Updated);
WorldSave save;assert(captureWorldSave(stream.regions,save) && save.edits.empty());
return 0;
}
const bool registered=test_harness::add("soil_coverage",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
namespace voxel_tests::column_equivalence {
int run(){
for(auto seed:{0u,1337u,0xffffffffu}){auto settings=terrainPreset(TerrainProfile::Frontier,seed);for(int cx:{-2,0,2})for(int cz:{-2,0,2})for(int cy:{0,1}){Chunk chunk;assert(sampleTerrainChunk(settings,{cx,cy,cz},chunk)==TerrainChunkStatus::Ready);for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){BlockType point;assert(sampleTerrainBlock(settings,{cx*16+x,cy*16+y,cz*16+z},point));assert(getChunkBlock(chunk,x,y,z)==point);}}}
for(int i=0;i<100;++i){DayClock c;c.phase=i/100.0;assert(advanceDayClock(c,1200*1000));assert(std::abs(c.phase-i/100.0)<1e-10);}
Environment e;e.effectsEnabled=true;e.fogEnabled=false;e.lightingEnabled=false;e.skyEnabled=false;
assert(e.effectsEnabled && !e.lightingEnabled && !e.fogEnabled && !e.skyEnabled);
return 0;
}
const bool registered=test_harness::add("column_equivalence",run);
}
