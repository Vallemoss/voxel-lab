// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/TerrainStream.hpp"
#include "player/BlockEditing.hpp"
#include "render/PackedVertex.hpp"
#include <cassert>
namespace voxel_tests::strata {
int run() {
    const auto s = terrainPreset(TerrainProfile::Strata,1337);
    TerrainStream stream(s);
    PlayerBody player;
    assert(resetTerrainStream(stream,player) == StreamStatus::Updated);
    auto& world = stream.regions.active;
    for (int z = -32; z < 32; ++z) for (int x = -32; x < 32; ++x) {
        int h = 0;
        assert(sampleTerrainHeight(s,x,z,h));
        assert(getBlock(world,x,h,z) == BlockType::Grass);
        assert(getBlock(world,x,h-1,z) == BlockType::Dirt);
        assert(getBlock(world,x,h-2,z) == BlockType::Dirt);
        assert(getBlock(world,x,h-3,z) == BlockType::Stone);
        assert(getBlock(world,x,0,z) == BlockType::Stone);
    }
    const RayVector eye{0, player.feet[1]+1, 0}, down{0,-1,0};
    for (int i = 0; i < 3; ++i)
        assert(applyBlockEdit(world,EditAction::Break,eye,down).status == EditStatus::Applied);
    const auto hit = castBlockRay(world,eye,down,6);
    assert(hit.type == BlockType::Stone && hit.status == RaycastStatus::Hit);
    assert(applyBlockEdit(world,EditAction::Break,eye,down).before == BlockType::Stone);
    assert(applyBlockEdit(world,EditAction::Place,eye,down,BlockType::Stone).status == EditStatus::Applied);
    assert(castBlockRay(world,eye,down,6).type == BlockType::Stone);
    const auto chunk = splitBlockPosition(hit.block).chunk;
    const auto mesh = buildChunkMesh(world,chunk);
    bool found = false;
    for (const auto& v : mesh.vertices) {
        PackedVertex packed{};
        assert(packVertex(v,packed));
        if (v.stone) {
            found = true;
            assert((packed.uv & 7u) >= 4 && (packed.uv & 7u) <= 7);
        }
    }
    assert(found);
return 0;
}
const bool registered=test_harness::add("strata",run);
}
