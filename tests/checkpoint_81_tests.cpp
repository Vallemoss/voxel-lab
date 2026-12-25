// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include <cassert>
int main(){
 WorldSave save;save.settings=terrainPreset(TerrainProfile::Reaches,1337);save.edits={{{0,-256,0},BlockType::Air},{{0,256,0},BlockType::Stone}};
 auto bytes=encodeWorldSave(save);WorldSave out;assert(!bytes.empty()&&decodeWorldSave(bytes,out));assert(out.settings.minimumSurfaceY==-64&&out.edits[0].position.y==-256);
 save.edits[0].position.y=-257;assert(!validWorldSave(save));
 TerrainRegionSet regions(terrainPreset(TerrainProfile::Reaches,1337));
 assert(ensureRegion(regions.active,{0,-9,0}));
 assert(!setBlock(regions.active,0,-257,0,BlockType::Stone));
 assert(queryBlock(regions.active,0,-257,0).status==BlockQueryStatus::RegionMissing);
 auto s=regions.settings;
 for(int cy=-16;cy<=16;cy+=2){Chunk chunk;assert(sampleTerrainChunk(s,{1,cy,-1},chunk)==TerrainChunkStatus::Ready);
 for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){BlockType t;assert(sampleTerrainBlock(s,{16+x,cy*16+y,-16+z},t));assert(t==getChunkBlock(chunk,x,y,z));}}
}
