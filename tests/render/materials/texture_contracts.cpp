// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/materials/TextureQuality.hpp"
#include <limits>
namespace voxel_tests::asset_density {
int run(){
static_assert(textureSize(TextureQuality::Low,AssetDensity::Environment)==16);
static_assert(textureSize(TextureQuality::Medium,AssetDensity::Environment)==32);
static_assert(textureSize(TextureQuality::High,AssetDensity::Character)==128);
assert(textureQualityAvailable(TextureQuality::Low) && textureQualityAvailable(TextureQuality::High));
return 0;
}
const bool registered=test_harness::add("asset_density",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/geometry/PackedVertex.hpp"
#include <limits>
namespace voxel_tests::stone_material {
int run(){
World w;assert(ensureRegion(w,{0,0,0}));assert(setBlock(w,0,0,0,BlockType::Stone));
auto mesh=buildChunkMesh(w,{0,0,0});assert(mesh.indices.size()==36);
for(auto v:mesh.vertices){PackedVertex p{};assert(v.stone && packVertex(v,p));assert(packedMaterial(p)==3);}

return 0;
}
const bool registered=test_harness::add("stone_material",run);
}
