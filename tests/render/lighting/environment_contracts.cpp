// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
namespace voxel_tests::day_clock {
int run(){
DayClock clock;clock.phase=.99;assert(advanceDayClock(clock,24));assert(std::abs(clock.phase-.01)<1e-9);
clock.running=false;assert(advanceDayClock(clock,60));assert(std::abs(clock.phase-.01)<1e-9);
assert(!advanceDayClock(clock,-1));assert(!advanceDayClock(clock,std::numeric_limits<double>::infinity()));
auto noon=sampleSun(.5),night=sampleSun(0);
assert(noon.daylight==1 && night.daylight==0);
for(int i=0;i<1000;++i){auto sun=sampleSun(i/1000.0);float length=0;for(float v:sun.direction)length+=v*v;assert(std::abs(length-1)<1e-5);}

return 0;
}
const bool registered=test_harness::add("day_clock",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
namespace voxel_tests::solar_lighting {
int run(){
auto noon=sampleSun(.5);assert(noon.direction[1]>.99);
auto moon=sampleCelestialLighting(0);assert(moon.direction[1]>.99&&moon.color[2]>moon.color[0]&&moon.ambient[0]<.1);
auto solar=sampleCelestialLighting(.5);assert(solar.direction==noon.direction&&solar.color==noon.color);
assert(moon.color[0]>0&&moon.color[0]<solar.color[0]);
auto dawn=sampleSun(.25);assert(dawn.direction[1]<.001);
Environment e;assert(!e.effectsEnabled && e.lightingEnabled);
return 0;
}
const bool registered=test_harness::add("solar_lighting",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include "diagnostics/Performance.hpp"
#include <limits>
namespace voxel_tests::sky_colors {
int run(){
auto noon=skyHorizon(1),night=skyHorizon(0);assert(noon[0]>night[0]);
RenderCounters c;c.nonIndexedTriangles=1;c.indicesSubmitted=6;assert(submittedTriangles(c)==3);

return 0;
}
const bool registered=test_harness::add("sky_colors",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
namespace voxel_tests::fog_colors {
int run(){
Environment e;assert(e.fogStart>=0 && e.fogEnd>e.fogStart);
for(int i=0;i<100;++i){auto c=skyHorizon(i/100.f);for(float v:c)assert(std::isfinite(v) && v>=0 && v<=1);}

return 0;
}
const bool registered=test_harness::add("fog_colors",run);
}

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
namespace voxel_tests::environment_switches {
int run(){
Environment e;e.clock.phase=.45;
assert(advanceDayClock(e.clock,600));assert(std::abs(e.clock.phase-.95)<1e-10);
e.clock.running=false;const auto p=e.clock.phase;assert(advanceDayClock(e.clock,600));assert(e.clock.phase==p);
e.effectsEnabled=false;assert(!e.effectsEnabled && e.lightingEnabled);
return 0;
}
const bool registered=test_harness::add("environment_switches",run);
}
