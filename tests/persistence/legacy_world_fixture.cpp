// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "persistence/Save.hpp"
namespace {
int run(){
// Frozen VLWS v1. Classic, seed 1337, one Stone edit at (-1,2,3).
    const std::vector<unsigned char> bytes{
        'V','L','W','S',1,0,0,0,1,0,0,0,57,5,0,0,8,0,0,0,20,0,0,0,1,0,0,0,
        255,255,255,255,2,0,0,0,3,0,0,0,3};
    WorldSave save;
    assert(decodeWorldSave(bytes,save));
    assert(save.settings.seed==1337 && save.edits.size()==1);
    assert(save.edits[0].position.x==-1 && save.edits[0].type==BlockType::Stone);
    assert(encodeWorldSave(save)==bytes);
    return 0;
}
const bool registered=test_harness::add("legacy_world_fixture",run);
}
