// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::edit_capture {
int run(){
TerrainStream stream(terrainPreset(TerrainProfile::Hollows,42));PlayerBody body;
assert(resetTerrainStream(stream,body)==StreamStatus::Updated);WorldSave s;
assert(captureWorldSave(stream.regions,s) && s.edits.empty());
assert(setBlock(stream.regions.active,-1,0,-1,BlockType::Air));
assert(setBlock(stream.regions.active,1,30,1,BlockType::Stone));
assert(captureWorldSave(stream.regions,s) && s.edits.size()==2);
BlockType old;assert(sampleTerrainBlock(s.settings,{-1,0,-1},old));
assert(setBlock(stream.regions.active,-1,0,-1,old));
assert(captureWorldSave(stream.regions,s) && s.edits.size()==1);
return 0;
}
const bool registered=test_harness::add("edit_capture",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
namespace voxel_tests::edit_restore {
int run(){
WorldSave s;s.settings=terrainPreset(TerrainProfile::Hollows,1337);
s.edits={{{-65,0,-65},BlockType::Air},{{0,0,0},BlockType::Air},{{1,30,1},BlockType::Stone}};
auto restored=restoreWorldSave(s);assert(restored);
assert(getBlock(restored->active,0,0,0)==BlockType::Air);
assert(getBlock(restored->active,1,30,1)==BlockType::Stone);
assert(restored->inactive.size()==1);WorldSave again;
assert(captureWorldSave(*restored,again));assert(encodeWorldSave(again)==encodeWorldSave(s));
s.edits.clear();for(int i=1;i<11;++i)s.edits.push_back({{i*64,0,0},BlockType::Air});
assert(!restoreWorldSave(s));
return 0;
}
const bool registered=test_harness::add("edit_restore",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "diagnostics/Benchmark.hpp"
#include <limits>
namespace voxel_tests::save_compatibility {
int run(){
const char* good[]{"voxel","--load","world.vlw","--save","next.vlw"};
auto c=parseBenchmarkArguments(5,good);assert(c.valid && c.loadWorld && c.saveWorld);
const char* bad[]{"voxel","--load","world.vlw","--seed","2"};
assert(!parseBenchmarkArguments(5,bad).valid);
const char* same[]{"voxel","--load","world.vlw","--save","world.vlw"};
assert(!parseBenchmarkArguments(5,same).valid);
return 0;
}
const bool registered=test_harness::add("save_compatibility",run);
}

#include "persistence/Save.hpp"
#include <cassert>
namespace voxel_tests::signed_save {
int run(){
 WorldSave save;save.settings=terrainPreset(TerrainProfile::Reaches,1337);save.edits={{{0,-256,0},BlockType::Air},{{0,256,0},BlockType::Stone}};
 auto bytes=encodeWorldSave(save);WorldSave out;assert(!bytes.empty()&&decodeWorldSave(bytes,out));assert(out.settings.minimumSurfaceY==-64&&out.edits[0].position.y==-256);
 save.edits[0].position.y=-257;assert(!validWorldSave(save));
 TerrainRegionSet regions(terrainPreset(TerrainProfile::Reaches,1337));
 assert(ensureRegion(regions.active,{0,-9,0}));
 assert(!setBlock(regions.active,0,-257,0,BlockType::Stone));
 assert(queryBlock(regions.active,0,-257,0).status==BlockQueryStatus::RegionMissing);
 auto s=regions.settings;
 for(int cy=-16;cy<=16;cy+=2){Chunk chunk;assert(sampleTerrainChunk(s,{1,cy,-1},chunk)==TerrainChunkStatus::Ready);
 for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){BlockType t;assert(sampleTerrainBlock(s,{16+x,cy*16+y,-16+z},t));assert(t==getChunkBlock(chunk,x,y,z));}}
return 0;
}
const bool registered=test_harness::add("signed_save",run);
}
