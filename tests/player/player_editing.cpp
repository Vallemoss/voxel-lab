// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/BlockEditing.hpp"
#include "player/PlayerMovement.hpp"
#include "world/World.hpp"
#include <cassert>
#include <iostream>
namespace voxel_tests::player_editing {
#ifdef NDEBUG
#error "Player editing tests require active assertions"
#endif

int run() {
    World world;assert(ensureRegion(world,{0,0,0}));assert(setBlock(world,1,1,1,BlockType::Dirt));
    PlayerBody player;player.feet={1,0.5,2.6};
    CollisionVector eye;assert(playerEyePosition(player,eye));
    const RayVector direction{0,1-eye[1],1-eye[2]};
    const auto pending=world.changes.chunks;
    auto result=applyPlayerBlockEdit(world,player,EditAction::Place,direction);
    assert(result.status==EditStatus::PlayerOverlap && samePosition(result.position,{1,1,2}));
    assert(countBlocks(world)==1 && world.changes.chunks==pending);
    assert(eye[1]>1.5); // The old point guard misses this shoulder/torso overlap
    assert(formatEditResult(result).find("player body")!=std::string::npos);

    player.feet[2]=2.8;assert(playerEyePosition(player,eye));
    result=applyPlayerBlockEdit(world,player,EditAction::Place,{0,1-eye[1],1-eye[2]});
    assert(result.status==EditStatus::Applied && getBlock(world,1,1,2)==BlockType::Grass);
    Aabb body;assert(playerBounds(player,body));assert(queryWorldBox(world,body).status==CollisionStatus::Clear);
    result=applyPlayerBlockEdit(world,player,EditAction::Break,{0,1-eye[1],1-eye[2]});
    assert(result.status==EditStatus::Applied && samePosition(result.position,{1,1,2}));
    assert(countBlocks(world)==1); // Fresh body-eye query targets the block just placed
    const auto unchanged=world.changes.chunks;
    PlayerBody invalid=player;invalid.width=0;
    assert(applyPlayerBlockEdit(world,invalid,EditAction::Place,{0,0,-1}).status==EditStatus::InvalidPlayerBody);
    assert(applyPlayerBlockEdit(world,invalid,EditAction::None,{0,0,-1}).status==EditStatus::NoAction);
    assert(world.changes.chunks==unchanged && countBlocks(world)==1);
    assert(applyPlayerBlockEdit(world,player,EditAction::Place,{0,0,0}).status==EditStatus::InvalidRay);
    std::cout << "Player editing tests passed; body-required origin, shoulder protection, allowed contact and no mutation on refusal" << '\n';
return 0;
}
const bool registered=test_harness::add("player_editing",run);
}
