// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Terrain.hpp"
struct LandformSurvey {
 bool supported=false, drainageCandidate=false;
 int height=0,slope=0,curvature=0,moisture=0,soilDepth=0,highlandWeight=0;
 BlockType surface=BlockType::Air;
};
// Generator context only: four-block symmetric derivatives; curvature is neighbor sum - 4*height.
// A drainage candidate in legacy profiles is a contour hint, never a connected river claim.
LandformSurvey surveyLandform(const TerrainSettings&,int x,int z);
