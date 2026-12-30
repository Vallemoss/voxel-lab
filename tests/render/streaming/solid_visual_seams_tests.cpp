// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include <cassert>
namespace voxel_tests::solid_visual_seams {
int run(){
 TerrainRegionSet source(terrainPreset(TerrainProfile::Wilds,1337));
 for(GridPosition key:std::array<GridPosition,7>{{{0,-2,0},{-1,-2,0},{1,-2,0},{0,-3,0},{0,-1,0},{0,-2,-1},{0,-2,1}}}){
  auto a=splitChunkPosition(key);auto [it,inserted]=source.inactive.try_emplace(RegionKey{a.region.x,a.region.y,a.region.z});
  if(inserted){it->second.position=a.region;for(auto& chunk:it->second.chunks)chunk.blocks.fill(BlockType::Stone);}
 }
 auto mesh=buildTerrainVisualMesh(source,{0,-2,0});assert(mesh.status==SurfaceStatus::Ready&&mesh.missingNeighborFaces==0&&mesh.indices.empty());
 auto& region=source.inactive.at({0,-1,0});assert(setRegionBlock(region,1,-20,1,BlockType::Air));
 auto opened=buildTerrainVisualMesh(source,{0,-2,0});assert(opened.indices.size()==36&&opened.missingNeighborFaces==0);
 for(auto vertex:opened.vertices)assert(vertex.material==3);
return 0;
}
const bool registered=test_harness::add("solid_visual_seams",run);
}
