// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/geometry/PackedVertex.hpp"
#include <limits>
namespace voxel_tests::packed_normals {
int run(){
World w;assert(ensureRegion(w,{0,0,0}));assert(setBlock(w,1,1,1,BlockType::Grass));
auto m=buildChunkMesh(w,{0,0,0});bool seen[6]{};
for(auto v:m.vertices){PackedVertex p{};assert(packVertex(v,p));assert(packedNormal(p)==v.normal);seen[v.normal]=true;}
for(bool b:seen)assert(b);
MeshVertex bad{};bad.normal=6;PackedVertex p{};assert(!packVertex(bad,p));
return 0;
}
const bool registered=test_harness::add("packed_normals",run);
}
