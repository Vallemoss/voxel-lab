// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
int main(){
for(int n:{0,1024,65536}){WorldSave s;
for(int i=0;i<n;++i)s.edits.push_back({{i,0,0},BlockType::Air});
auto encoded=encodeWorldSave(s);assert(encoded.size()==28+std::size_t(n)*13);
WorldSave decoded;assert(decodeWorldSave(encoded,decoded));assert(encodeWorldSave(decoded)==encoded);
}
}
