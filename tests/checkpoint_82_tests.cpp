// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/TerrainStream.hpp"
#include "terrain/TerrainScene.hpp"
#include "persistence/Save.hpp"
#include <cassert>
int main(){
 for(int h:{-48,0,120}) {
  TerrainSettings s{1337,h,h,TerrainProfile::Reaches};TerrainStream stream(s);PlayerBody p;
  assert(resetTerrainStream(stream,p)==StreamStatus::Updated);
  assert(p.feet[1]==h+0.5 && stream.center.y==terrainOriginLowerRegion(s));
  assert(countRegions(stream.regions.active)==8);
  assert(setBlock(stream.regions.active,0,h,0,BlockType::Dirt));
  WorldSave save;assert(captureWorldSave(stream.regions,save));auto restored=restoreWorldSave(save);assert(restored);
  assert(queryBlock(restored->active,0,h,0).type==BlockType::Dirt);
  stream.regions.active.changes.chunks.clear();
  p.feet[1]=(stream.center.y+1)*32+18.0;
  auto status=followTerrainPlayer(stream,p);assert(status==StreamStatus::Updated || status==StreamStatus::Stable);
  assert(queryBlock(stream.regions.active,0,int(p.feet[1]),0).status==BlockQueryStatus::Available);
  stream.regions.active.changes.chunks.clear();assert(resetTerrainStream(stream,p)==StreamStatus::Updated);
  assert(queryBlock(stream.regions.active,0,h,0).type==BlockType::Dirt);
  auto factory=createTerrainWorld(s);assert(factory);PlayerBody q;assert(trySpawnTerrainPlayer(*factory,q).status==TerrainSpawnStatus::Placed);
 }
}
