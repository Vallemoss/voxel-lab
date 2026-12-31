// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include "render/horizon/CaveColumnCache.hpp"
#include "terrain/TerrainRegions.hpp"
#include <cassert>
namespace {
void same(const HorizonMesh& a,const HorizonMesh& b){
 assert(a.ready&&b.ready&&a.indices==b.indices&&a.vertices.size()==b.vertices.size());
 for(std::size_t i=0;i<a.vertices.size();++i){const auto x=a.vertices[i],y=b.vertices[i];assert(x.x==y.x&&x.y==y.y&&x.z==y.z&&x.u==y.u&&x.v==y.v&&x.flags==y.flags);}
}
int run(){
 CaveColumnCache borders;
 const auto terrain=terrainPreset(TerrainProfile::GeologyV9,1337);
 const auto origin=buildExactColumnMesh(terrain,-1,-1,nullptr,&borders);
 assert(origin.ready && borders.size()==128);
 const auto east=buildExactColumnMesh(terrain,0,-1,nullptr,&borders);
 assert(east.generatedColumnCacheHits==36);
 same(east,buildExactColumnMesh(terrain,0,-1));
 CaveColumnCache cache;TerrainSettings s{1337,0,0,TerrainProfile::Reaches};
 auto first=buildCaveHorizonMesh(s,0,0,nullptr,&cache);assert(first.generatedColumnCacheHits==0);
 auto next=buildCaveHorizonMesh(s,1,0,nullptr,&cache);same(next,buildCaveHorizonMesh(s,1,0));assert(next.generatedColumnCacheHits==12);
 auto repeated=buildCaveHorizonMesh(s,1,0,nullptr,&cache);same(repeated,next);assert(repeated.generatedColumnCacheHits==36);
 TerrainRegionSet source(s);assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(source.active,2,2,2,BlockType::OakPlanks));same(buildCaveHorizonMesh(s,0,0,&source,&cache),buildCaveHorizonMesh(s,0,0,&source));
 assert(setBlock(source.active,2,2,2,BlockType::Air));same(buildCaveHorizonMesh(s,0,0,&source,&cache),buildCaveHorizonMesh(s,0,0,&source));
 for(int x=-8;x<9;++x)for(int z=-2;z<3;++z)same(buildCaveHorizonMesh(s,x,z,nullptr,&cache),buildCaveHorizonMesh(s,x,z));
 assert(cache.size()<=CaveColumnCache::Capacity);++s.seed;assert(buildCaveHorizonMesh(s,-1,-1,nullptr,&cache).generatedColumnCacheHits==0);
 return 0;
}const bool registered=test_harness::add("cave_column_cache_preserves_geometry_edits_and_bounded_storage",run);
}
