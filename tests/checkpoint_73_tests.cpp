// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
int main(){
DayClock clock;clock.phase=.99;assert(advanceDayClock(clock,24));assert(std::abs(clock.phase-.01)<1e-9);
clock.running=false;assert(advanceDayClock(clock,60));assert(std::abs(clock.phase-.01)<1e-9);
assert(!advanceDayClock(clock,-1));assert(!advanceDayClock(clock,std::numeric_limits<double>::infinity()));
auto noon=sampleSun(.5),night=sampleSun(0);
assert(noon.daylight==1 && night.daylight==0);
for(int i=0;i<1000;++i){auto sun=sampleSun(i/1000.0);float length=0;for(float v:sun.direction)length+=v*v;assert(std::abs(length-1)<1e-5);}

}
