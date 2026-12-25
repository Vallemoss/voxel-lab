// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainVisual.hpp"
#include <array>
#include <cstdint>
#include <limits>
bool readTerrainVisualChunk(const TerrainRegionSet& source,GridPosition key,Chunk& out) {
 const auto region=splitChunkPosition(key).region;
 for(const auto* map:{&source.active.regions,&source.inactive}) {
  auto found=map->find({region.x,region.y,region.z});
  if(found!=map->end())if(auto chunk=findRegionChunk(found->second,key)){out=*chunk;return true;}
 }
 return sampleTerrainChunk(source.settings,key,out)==TerrainChunkStatus::Ready;
}
ChunkMeshData buildTerrainVisualMesh(const TerrainRegionSet& source,GridPosition key) {
 World neighborhood;neighborhood.minimumY=WorldMinimumY;neighborhood.maximumY=WorldMaximumY;
 constexpr std::array<GridPosition,7> offsets{{{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
 for(auto d:offsets) {
  auto x=std::int64_t(key.x)+d.x,y=std::int64_t(key.y)+d.y,z=std::int64_t(key.z)+d.z;
  if(x<std::numeric_limits<int>::min()||x>std::numeric_limits<int>::max()||y<std::numeric_limits<int>::min()||y>std::numeric_limits<int>::max()||z<std::numeric_limits<int>::min()||z>std::numeric_limits<int>::max())return {};
  GridPosition p{int(x),int(y),int(z)};Chunk chunk;
  if(!readTerrainVisualChunk(source,p,chunk))return {};
  auto address=splitChunkPosition(p);
  auto [it,inserted]=neighborhood.regions.try_emplace({address.region.x,address.region.y,address.region.z});
  if(inserted)it->second.position=address.region;
  auto local=address.localChunk;
  it->second.chunks[local.x+RegionWidth*(local.z+RegionDepth*local.y)]=std::move(chunk);
 }
 return buildChunkMesh(neighborhood,key);
}
