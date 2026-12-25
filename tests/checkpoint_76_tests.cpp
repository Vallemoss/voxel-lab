// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include "terrain/TerrainStream.hpp"
#include <cassert>
#include "render/Environment.hpp"
#include <limits>
int main(){
Environment e;assert(e.fogStart>=0 && e.fogEnd>e.fogStart);
for(int i=0;i<100;++i){auto c=skyHorizon(i/100.f);for(float v:c)assert(std::isfinite(v) && v>=0 && v<=1);}

}
