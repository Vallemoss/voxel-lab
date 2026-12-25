// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
int main(){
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
}
