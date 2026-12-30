// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "TestHarness.hpp"
#include "render/torch/TorchSmoke.hpp"
#include "render/torch/FlameAnimation.hpp"
#include <cassert>
#include <cmath>
#include <limits>
namespace {int smokeTest(){
 std::array<TorchInstance,100> sources;for(unsigned i=0;i<sources.size();++i)sources[i]={{int(i%10),2,int(i/10)},BlockType::Torch};
 for(double seconds:{0.,.1,.43,.85,1.,3599.99,3600.,3600.01,1e6}){
  const auto batch=gatherTorchSmoke(sources,{4,3,4},seconds);
  assert(batch.count<=SmokeParticleLimit&&batch.sources<=SmokeSourceLimit);
  assert(batch.particles==gatherTorchSmoke(sources,{4,3,4},seconds).particles);
  for(unsigned i=0;i<batch.count;++i){const auto& p=batch.particles[i];assert(p.diameter>=.112f&&p.diameter<=.204f&&p.alpha>=0&&p.alpha<=1&&p.frame<4);if(i)assert(batch.particles[i-1].distanceSquared>=p.distanceSquared);}
  const auto reserved=gatherTorchSmoke(sources,{4,3,4},seconds,46,23);assert(reserved.count+2<=48&&reserved.sources+1<=24);
 }
 assert(gatherTorchSmoke(sources,{1000,0,0},1).count==0);
 assert(gatherTorchSmoke({}, {0,0,0},1).count==0);
 assert(gatherTorchSmoke(sources,{0,0,0},-1).count==0);
 assert(gatherTorchSmoke(sources,{0,0,0},std::numeric_limits<double>::quiet_NaN()).count==0);
 // Time partitions use the same active visual clock, with no state inherited by source rank.
 for(int fps:{30,60,144}){
  double active=0;for(int i=0;i<fps*3;++i)active=advanceEffectClock(active,1./fps);
  const auto timed=gatherTorchSmoke(sources,{4,3,4},active),reference=gatherTorchSmoke(sources,{4,3,4},3);
  assert(timed.count==reference.count);for(unsigned i=0;i<timed.count;++i){assert(std::abs(timed.particles[i].alpha-reference.particles[i].alpha)<.0001);for(int c=0;c<3;++c)assert(std::abs(timed.particles[i].position[c]-reference.particles[i].position[c])<.00001);}
  assert(torchFlameFrame(active)==torchFlameFrame(3));
 }
 assert(advanceEffectClock(2,3)==2.25&&advanceEffectClock(2,0)==2);
 assert(std::abs(advanceEffectClock(3599.99,.02)-3600.01)<1e-8);
 assert(advanceEffectClock(2,std::numeric_limits<double>::infinity())==2);
 return 0;}const bool reg=test_harness::add("bounded_source_stable_smoke_and_active_time",smokeTest);}
