// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/PlayerView.hpp"
#include "world/World.hpp"
#include <cassert>
namespace voxel_tests::sprint_visual_history {
int run(){
 World world;assert(ensureRegion(world,{0,0,0}));PlayerBody body;body.feet={2,12,2};PlayerPhysicsState state;
 for(int i=0;i<60;++i){
  auto result=advancePlayerPhysics(world,body,state,{PlayerSprintSpeed,0,0},false,PlayerPhysicsTick*1.5);
  assert(result.status==PlayerPhysicsStatus::Completed);
  auto view=samplePlayerView(world,body,state,true);assert(view.status==PlayerViewStatus::Ready);
  assert(view.mode==PlayerViewMode::Interpolated);
 }
return 0;
}
const bool registered=test_harness::add("sprint_visual_history",run);
}
