// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include "diagnostics/Performance.hpp"
#include <limits>
int main(){
auto noon=skyHorizon(1),night=skyHorizon(0);assert(noon[0]>night[0]);
RenderCounters c;c.nonIndexedTriangles=1;c.indicesSubmitted=6;assert(submittedTriangles(c)==3);

}
