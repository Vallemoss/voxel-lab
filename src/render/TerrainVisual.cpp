// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainVisual.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
#include <limits>
namespace {
bool same(const TerrainSettings& a,const TerrainSettings& b){return a.seed==b.seed&&a.profile==b.profile&&a.minimumSurfaceY==b.minimumSurfaceY&&a.maximumSurfaceY==b.maximumSurfaceY;}
bool sourceChunk(const TerrainRegionSet& source,GridPosition key,Chunk& out) {
 const auto region=splitChunkPosition(key).region;
 for(const auto* map:{&source.active.regions,&source.inactive}) {
  auto found=map->find({region.x,region.y,region.z});
  if(found!=map->end())if(auto chunk=findRegionChunk(found->second,key)){out=*chunk;return true;}
 }
 return sampleTerrainChunk(source.settings,key,out)==TerrainChunkStatus::Ready;
}
}
bool readTerrainVisualChunk(const TerrainRegionSet& source,GridPosition key,Chunk& out,TerrainVisualCache* cache) {
 ChunkKey address{key.x,key.y,key.z};
 if(cache){
  if(!cache->settings||!same(*cache->settings,source.settings)){cache->chunks.clear();cache->settings=source.settings;}
  if(auto found=cache->chunks.find(address);found!=cache->chunks.end()){out=found->second;++cache->hits;return true;}
 }
 if(!sourceChunk(source,key,out))return false;
 if(cache){if(cache->chunks.size()>=TerrainVisualCache::Limit)cache->chunks.erase(cache->chunks.begin());cache->chunks.insert_or_assign(address,out);++cache->sourceReads;}
 return true;
}
ChunkMeshData buildTerrainVisualMesh(const TerrainRegionSet& source,GridPosition key,TerrainVisualCache* cache) {
 constexpr std::array<GridPosition,7> offsets{{{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
 std::array<Chunk,7> chunks;
 if(!readTerrainVisualChunk(source,key,chunks[0],cache))return {};
 if(std::none_of(chunks[0].blocks.begin(),chunks[0].blocks.end(),isOpaqueFullCube)){
  ChunkMeshData empty;empty.status=SurfaceStatus::Ready;return empty;
 }
 for(std::size_t i=1;i<offsets.size();++i){
  auto d=offsets[i];auto x=std::int64_t(key.x)+d.x,y=std::int64_t(key.y)+d.y,z=std::int64_t(key.z)+d.z;
  if(x<std::numeric_limits<int>::min()||x>std::numeric_limits<int>::max()||y<std::numeric_limits<int>::min()||y>std::numeric_limits<int>::max()||z<std::numeric_limits<int>::min()||z>std::numeric_limits<int>::max())return {};
  if(!readTerrainVisualChunk(source,{int(x),int(y),int(z)},chunks[i],cache))return {};
 }
 std::array<const Chunk*,6> neighbors;for(std::size_t i=0;i<6;++i)neighbors[i]=&chunks[i+1];
 return buildChunkMesh(buildChunkSurface(chunks[0],neighbors,key));
}
void invalidateTerrainVisualCache(TerrainVisualCache& cache,GridPosition block){
 auto key=splitBlockPosition(block).chunk;cache.chunks.erase({key.x,key.y,key.z});
}
