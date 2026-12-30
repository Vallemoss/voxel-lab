// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::save_validation {
int run(){
WorldSave s; assert(validWorldSave(s));
WorldSave falls{terrainPreset(TerrainProfile::GeologyV6,1337),{{{2,4,2},BlockType::WaterFalling}}};
WorldSave loaded;
assert(decodeWorldSave(encodeWorldSave(falls),loaded));
assert(loaded.edits.size()==1&&loaded.edits.front().type==BlockType::WaterFalling);
s.edits={{{-1,0,1},BlockType::Air},{{0,0,1},BlockType::Stone}};
assert(validWorldSave(s));s.edits.push_back(s.edits.back());assert(!validWorldSave(s));
s.edits.clear();s.settings.profile=static_cast<TerrainProfile>(999);assert(!validWorldSave(s));
return 0;
}
const bool registered=test_harness::add("save_validation",run);
}

#include "persistence/Save.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::portable_codec {
int run(){
WorldSave s;auto a=encodeWorldSave(s);assert(a.size()==28 && a[4]==1);
s.edits={{{-1,2,3},BlockType::Stone}};a=encodeWorldSave(s);
assert(a.size()==41 && a[28]==255 && a[31]==255 && a[40]==3);
assert(a==encodeWorldSave(s));
return 0;
}
const bool registered=test_harness::add("portable_codec",run);
}

#include "persistence/Save.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::decode_failures {
int run(){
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

return 0;
}
const bool registered=test_harness::add("decode_failures",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::save_inspection {
int run(){
for(int n:{0,1024,65536}){WorldSave s;
for(int i=0;i<n;++i)s.edits.push_back({{i,0,0},BlockType::Air});
auto encoded=encodeWorldSave(s);assert(encoded.size()==28+std::size_t(n)*13);
WorldSave decoded;assert(decodeWorldSave(encoded,decoded));assert(encodeWorldSave(decoded)==encoded);
}
return 0;
}
const bool registered=test_harness::add("save_inspection",run);
}
