// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/ViewDistance.hpp"
#include <cassert>
namespace voxel_tests::signed_generation {
int run(){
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
return 0;
}
const bool registered=test_harness::add("signed_generation",run);
}

#include "terrain/TerrainStream.hpp"
#include "terrain/TerrainScene.hpp"
#include "persistence/Save.hpp"
#include <cassert>
namespace voxel_tests::vertical_spawn {
int run(){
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
return 0;
}
const bool registered=test_harness::add("vertical_spawn",run);
}

#include "terrain/TerrainStream.hpp"
#include "persistence/Save.hpp"
#include <cassert>
namespace voxel_tests::deep_excavation {
int run(){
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
return 0;
}
const bool registered=test_harness::add("deep_excavation",run);
}
