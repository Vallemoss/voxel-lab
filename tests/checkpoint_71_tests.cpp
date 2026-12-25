// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/PackedVertex.hpp"
#include <limits>
int main(){
World w;assert(ensureRegion(w,{0,0,0}));assert(setBlock(w,0,0,0,BlockType::Stone));
auto mesh=buildChunkMesh(w,{0,0,0});assert(mesh.indices.size()==36);
for(auto v:mesh.vertices){PackedVertex p{};assert(v.stone && packVertex(v,p));assert(p.uv&4);}

}
