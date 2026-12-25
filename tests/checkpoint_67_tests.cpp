// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
int main(){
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
}
