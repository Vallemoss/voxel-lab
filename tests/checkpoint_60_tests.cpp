// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include <cassert>
#include <limits>
int main(){
WorldSave s;s.settings=terrainPreset(TerrainProfile::Hollows,42);
s.edits={{{-2147483647-1,31,2147483647},BlockType::Stone}};
const auto good=encodeWorldSave(s);WorldSave out;
assert(decodeWorldSave(good,out) && encodeWorldSave(out)==good);
for(std::size_t i=0;i<good.size();++i) {
assert(!decodeWorldSave(std::span(good).first(i),out));assert(encodeWorldSave(out)==good);
}
auto bad=good;bad[40]=255;assert(!decodeWorldSave(bad,out));
bad=good;bad.push_back(0);assert(!decodeWorldSave(bad,out));
bad=good;bad[4]=2;assert(!decodeWorldSave(bad,out));
for(int j=0;j<1000;++j){bad=good;bad[24]=static_cast<unsigned char>(j);bad[25]=static_cast<unsigned char>(j>>8);
if(j!=1)assert(!decodeWorldSave(bad,out));}

}
