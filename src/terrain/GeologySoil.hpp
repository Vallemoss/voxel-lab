// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Terrain.hpp"
struct GeologySoil {
 int waterHeight=0;
 int slope=0,curvature=0,lithology=0,deposition=0,depth=0;
 bool perched=false;
 int aquiferTop=-300,aquiferBottom=-300;
 bool springVent=false;
 int fallBase=-300,recess=-300;
 BlockType surface=BlockType::Stone;
};
// Total loose-layer depth includes the surface; grass is assigned only to the upper envelope.
GeologySoil sampleGeologySoil(const TerrainSettings&,int x,int z,int height);
BlockType geologySoilLayer(const GeologySoil&,int y,int height);
