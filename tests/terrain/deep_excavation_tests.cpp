// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/TerrainStream.hpp"
#include "persistence/Save.hpp"
#include <cassert>
int main(){
 TerrainStream stream(terrainPreset(TerrainProfile::Reaches,1337));PlayerBody player;
 assert(resetTerrainStream(stream,player)==StreamStatus::Updated);
 auto& world=stream.regions.active;const int top=int(player.feet[1]-0.5);
 assert(stream.regions.inactiveLimit==32);
 for(int y=top;y>=-254;--y){
  for(int yy=y;yy<=y+2;++yy)if(queryBlock(world,0,yy,0).status==BlockQueryStatus::Available)assert(setBlock(world,0,yy,0,BlockType::Air));
  player.feet={0,double(y)-0.49,0};world.changes.chunks.clear();
  const auto status=followTerrainPlayer(stream,player);
  assert(status==StreamStatus::Stable||status==StreamStatus::Updated);
  assert(terrainBodyFits(world,player));assert(stream.regions.inactive.size()<=stream.regions.inactiveLimit);
 }
 WorldSave save;assert(captureWorldSave(stream.regions,save));auto restored=restoreWorldSave(save);assert(restored);
 WorldSave again;assert(captureWorldSave(*restored,again));assert(encodeWorldSave(save)==encodeWorldSave(again));
 assert(resetTerrainStream(stream,player)==StreamStatus::Updated);
 for(int y=top;y>top-8;--y)if(queryBlock(stream.regions.active,0,y,0).status==BlockQueryStatus::Available)assert(getBlock(stream.regions.active,0,y,0)==BlockType::Air);
}
