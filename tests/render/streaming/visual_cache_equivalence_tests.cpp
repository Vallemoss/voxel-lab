// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include "render/geometry/PackedVertex.hpp"
#include <cassert>
namespace voxel_tests::visual_cache_equivalence {
int run(){
 static_assert(sizeof(BlockType)==1);
 TerrainRegionSet source(terrainPreset(TerrainProfile::Wilds,1337));TerrainVisualCache cache;
 auto equal=[](const auto& a,const auto& b){
  assert(a.status==b.status&&a.indices==b.indices&&a.vertices.size()==b.vertices.size()&&a.representedBlocks==b.representedBlocks&&a.missingNeighborFaces==b.missingNeighborFaces);
  for(std::size_t i=0;i<a.vertices.size();++i){
   auto p=a.vertices[i],q=b.vertices[i];assert(p.x==q.x&&p.y==q.y&&p.z==q.z&&p.u==q.u&&p.v==q.v&&p.normal==q.normal&&p.material==q.material);
  }
 };
 for(int y=-16;y<=16;++y){auto fresh=buildTerrainVisualMesh(source,{0,y,0}),retained=buildTerrainVisualMesh(source,{0,y,0},&cache);equal(fresh,retained);}
 assert(cache.hits>0&&cache.sourceReads<33*7&&cache.chunks.size()<=TerrainVisualCache::Limit);
 assert(activateTerrainRegion(source,{0,-1,0})==TerrainRegionStatus::Generated);
 assert(setBlock(source.active,0,-16,0,BlockType::Air));invalidateTerrainVisualCache(cache,{0,-16,0});
 equal(buildTerrainVisualMesh(source,{0,-1,0}),buildTerrainVisualMesh(source,{0,-1,0},&cache));
 for(int x=0;x<4200;++x){Chunk chunk;assert(readTerrainVisualChunk(source,{x,-17,0},chunk,&cache));}
 assert(cache.chunks.size()<=TerrainVisualCache::Limit);
return 0;
}
const bool registered=test_harness::add("visual_cache_equivalence",run);
}
