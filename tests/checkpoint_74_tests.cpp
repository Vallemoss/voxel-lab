// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
int main(){
auto noon=sampleSun(.5);assert(noon.direction[1]>.99);
auto dawn=sampleSun(.25);assert(dawn.direction[1]<.001);
Environment e;assert(!e.effectsEnabled && e.lightingEnabled);
}
