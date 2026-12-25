// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
int main(){
WorldSave s;s.settings=terrainPreset(TerrainProfile::Hollows,1337);
s.edits={{{-65,0,-65},BlockType::Air},{{0,0,0},BlockType::Air},{{1,30,1},BlockType::Slate}};
auto restored=restoreWorldSave(s);assert(restored);
assert(getBlock(restored->active,0,0,0)==BlockType::Air);
assert(getBlock(restored->active,1,30,1)==BlockType::Slate);
assert(restored->inactive.size()==1);WorldSave again;
assert(captureWorldSave(*restored,again));assert(encodeWorldSave(again)==encodeWorldSave(s));
s.edits.clear();for(int i=1;i<11;++i)s.edits.push_back({{i*64,0,0},BlockType::Air});
assert(!restoreWorldSave(s));
}
