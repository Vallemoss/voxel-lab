// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
int main(){
Environment e;e.clock.phase=.45;
assert(advanceDayClock(e.clock,600));assert(std::abs(e.clock.phase-.95)<1e-10);
e.clock.running=false;const auto p=e.clock.phase;assert(advanceDayClock(e.clock,600));assert(e.clock.phase==p);
e.effectsEnabled=false;assert(!e.effectsEnabled && e.lightingEnabled);
}
