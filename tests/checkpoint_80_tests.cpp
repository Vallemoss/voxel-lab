// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/TerrainChunk.hpp"
#include "terrain/ViewDistance.hpp"
#include <cassert>
int main(){
 auto s=terrainPreset(TerrainProfile::Reaches,1337);assert(validTerrainSettings(s));
 bool negative=false,positive=false;
 for(int z=-2048;z<=2048;z+=128)for(int x=-2048;x<=2048;x+=128){int h;assert(sampleTerrainHeight(s,x,z,h));assert(h>=s.minimumSurfaceY&&h<=s.maximumSurfaceY);negative|=h<0;positive|=h>0;}
 assert(negative&&positive);
 for(int cy:{-17,-16,-9,-1,0,7,15,16,17})for(int cx:{-2,0,3}){
  Chunk c;assert(sampleTerrainChunk(s,{cx,cy,1},c)==TerrainChunkStatus::Ready);
  for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){BlockType t;assert(sampleTerrainBlock(s,{cx*16+x,cy*16+y,16+z},t));assert(t==getChunkBlock(c,x,y,z));}
 }
 for(int y:{-257,257}){BlockType t;assert(sampleTerrainBlock(s,{0,y,0},t)&&t==BlockType::Air);}
 BlockType t;assert(sampleTerrainBlock(s,{0,-256,0},t)&&t==BlockType::Stone);
}
