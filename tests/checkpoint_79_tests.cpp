// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/ViewDistance.hpp"
#include <cassert>
int main(){assert(parseViewDistance("12")==12);assert(parseViewDistance("32")==32);for(auto s:{"11","33","-12","12x","","999999999999"})assert(!parseViewDistance(s));assert(viewRadiusBlocks(12)==192 && viewRadiusBlocks(32)==512);assert(insideVerticalDomain(-256)&&insideVerticalDomain(256)&&!insideVerticalDomain(-257)&&!insideVerticalDomain(257));}
