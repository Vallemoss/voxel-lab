// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
namespace {
int run(){
WorldSave old;
    TerrainStream stream;
    PlayerBody body;
    bool spawn=false;
    assert(restorePlayableSave(old,stream,body,spawn)&&spawn);
    assert(terrainBodyFits(stream.regions.active,body));
    WorldSave saved;
    auto& session=saved.session.emplace();
    session.feet={510.0,51.0,-510.0};
    session.inventory.slots[0]=survival::fresh(survival::Item::Dirt,12);
    saved.edits={{{510,51,-510},BlockType::Air},{{510,52,-510},BlockType::Air},{{510,53,-510},BlockType::Air}};
    assert(restorePlayableSave(saved,stream,body,spawn)&&!spawn);
    assert(stream.center.x==16&&stream.center.z==-16&&body.feet==session.feet);
    saved.edits[0].type=BlockType::Stone;
    assert(restorePlayableSave(saved,stream,body,spawn)&&spawn);
    assert(body.feet!=session.feet&&terrainBodyFits(stream.regions.active,body));
    assert(session.inventory.count(survival::Item::Dirt)==12);
    return 0;
}
const bool registered=test_harness::add("playable_restore",run);
}
