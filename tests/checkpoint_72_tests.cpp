// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/PackedVertex.hpp"
#include <limits>
int main(){
World w;assert(ensureRegion(w,{0,0,0}));assert(setBlock(w,1,1,1,BlockType::Grass));
auto m=buildChunkMesh(w,{0,0,0});bool seen[6]{};
for(auto v:m.vertices){PackedVertex p{};assert(packVertex(v,p));assert(((p.uv>>3)&7)==v.normal);seen[v.normal]=true;}
for(bool b:seen)assert(b);
MeshVertex bad{};bad.normal=6;PackedVertex p{};assert(!packVertex(bad,p));
}
