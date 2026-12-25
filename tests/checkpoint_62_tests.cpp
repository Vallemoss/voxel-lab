// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include <limits>
int main(){
TerrainStream stream(terrainPreset(TerrainProfile::Hollows,42));PlayerBody body;
assert(resetTerrainStream(stream,body)==StreamStatus::Updated);WorldSave s;
assert(captureWorldSave(stream.regions,s) && s.edits.empty());
assert(setBlock(stream.regions.active,-1,0,-1,BlockType::Air));
assert(setBlock(stream.regions.active,1,30,1,BlockType::Stone));
assert(captureWorldSave(stream.regions,s) && s.edits.size()==2);
BlockType old;assert(sampleTerrainBlock(s.settings,{-1,0,-1},old));
assert(setBlock(stream.regions.active,-1,0,-1,old));
assert(captureWorldSave(stream.regions,s) && s.edits.size()==1);
}
