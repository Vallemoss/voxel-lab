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
bool primeVisualColumn(const TerrainRegionSet& source,GridPosition key,TerrainVisualCache& cache){
 std::array<Chunk,33> chunks;
 for(int z=0;z<16;++z)for(int x=0;x<16;++x){
  std::array<BlockType,513> cells;
  if(!sampleTerrainRange(source.settings,key.x*16+x,key.z*16+z,-256,cells))return false;
  for(int y=0;y<513;++y)chunks[y/16].blocks[x+16*(z+16*(y%16))]=cells[y];
 }
 for(int i=0;i<33;++i){
  GridPosition position{key.x,i-16,key.z};auto region=splitChunkPosition(position).region;
  for(const auto* map:{&source.active.regions,&source.inactive}){
   auto it=map->find({region.x,region.y,region.z});
   if(it!=map->end())if(auto stored=findRegionChunk(it->second,position)){chunks[i]=*stored;break;}
  }
 }
 while(cache.chunks.size()+33>TerrainVisualCache::Limit)cache.chunks.erase(cache.chunks.begin());
 for(int i=0;i<33;++i)cache.chunks.insert_or_assign(ChunkKey{key.x,i-16,key.z},std::move(chunks[i]));
 cache.sourceReads+=33;++cache.primedColumns;return true;
}

}
bool readTerrainVisualChunk(const TerrainRegionSet& source,GridPosition key,Chunk& out,TerrainVisualCache* cache) {
 // Signed world boundary neighbors are immutable Air. Do not fill the
 // bounded signed-column cache with two extra chunks per completed column.
 if(cache&&hasSignedTerrain(source.settings.profile)&&(key.y<-16||key.y>16))return sourceChunk(source,key,out);
 ChunkKey address{key.x,key.y,key.z};
 if(cache){
  if(!cache->settings||!same(*cache->settings,source.settings)){cache->chunks.clear();cache->settings=source.settings;}
  if(auto found=cache->chunks.find(address);found!=cache->chunks.end()){out=found->second;++cache->hits;return true;}
 }
 if(cache&&cache->verticalBatching&&hasSignedTerrain(source.settings.profile)&&key.y>=-16&&key.y<=16&&key.x>INT32_MIN/16&&key.x<INT32_MAX/16&&key.z>INT32_MIN/16&&key.z<INT32_MAX/16){
  if(!primeVisualColumn(source,key,*cache))return false;
  out=cache->chunks.at(address);return true;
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

BlockType readTerrainVisualCell(const TerrainRegionSet& source,GridPosition position,int generatedHeight){
 auto address=splitBlockPosition(position);auto region=splitChunkPosition(address.chunk).region;
 for(const auto* map:{&source.active.regions,&source.inactive}){
  auto it=map->find({region.x,region.y,region.z});
  if(it!=map->end())if(auto chunk=findRegionChunk(it->second,address.chunk))return getChunkBlock(*chunk,address.local.x,address.local.y,address.local.z);
 }
 return terrainLayer(source.settings,position,generatedHeight);
}
