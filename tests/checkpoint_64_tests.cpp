// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "diagnostics/Benchmark.hpp"
#include <limits>
int main(){
const char* good[]{"voxel","--load","world.vlw","--save","next.vlw"};
auto c=parseBenchmarkArguments(5,good);assert(c.valid && c.loadWorld && c.saveWorld);
const char* bad[]{"voxel","--load","world.vlw","--seed","2"};
assert(!parseBenchmarkArguments(5,bad).valid);
const char* same[]{"voxel","--load","world.vlw","--save","world.vlw"};
assert(!parseBenchmarkArguments(5,same).valid);
}
