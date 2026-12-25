// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Coordinates.hpp"
#include <array>
#include <vector>
#include <string>
struct DebugView {
 bool valid=false;
 GridPosition block{},chunk{},local{},region{};
 std::string facing;
 double pitch=0;
};
DebugView inspectDebugView(const std::array<double,3>& feet,const std::array<double,3>& direction,double pitch);
std::string formatDebugView(const DebugView&);
std::vector<std::array<float,3>> makeChunkBorderLines(GridPosition center,int spacing);
