// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include <cassert>
namespace voxel_tests::empty_visual_target {
int run(){
 TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});TerrainVisualCache cache;
 auto empty=buildTerrainVisualMesh(source,{0,10,0},&cache);
 assert(empty.status==SurfaceStatus::Ready&&empty.indices.empty()&&!empty.localBounds.present&&cache.sourceReads==1);
 assert(activateTerrainRegion(source,{0,5,0})==TerrainRegionStatus::Generated);
 assert(setBlock(source.active,1,160,1,BlockType::Stone));invalidateTerrainVisualCache(cache,{1,160,1});
 auto edited=buildTerrainVisualMesh(source,{0,10,0},&cache);assert(edited.indices.size()==36&&edited.representedBlocks==1);
return 0;
}
const bool registered=test_harness::add("empty_visual_target",run);
}
