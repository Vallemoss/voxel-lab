// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "GeologyFields.hpp"
// Existing decorative assets only: grass, tall grass and three flowers.
// -1 rejects a sparse candidate; the caller still verifies stored ground/air support.
int geologyPlantKind(std::uint32_t seed,int x,int z,int terrainHeight,std::uint32_t candidateHash,bool refined=false,bool coastal=false,bool springs=false);
