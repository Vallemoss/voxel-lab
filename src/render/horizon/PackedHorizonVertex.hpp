// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "HorizonMesh.hpp"
#include <cmath>
#include <optional>
// 1/80 units represent half-block faces, 0.9 sources and all seven flow levels.
struct PackedHorizonVertex {std::int16_t x,y,z;std::uint16_t u,v,flags;};
static_assert(sizeof(PackedHorizonVertex)==12);
inline std::optional<PackedHorizonVertex> packHorizonVertex(const HorizonVertex& p){
 const float values[]{p.x*80,p.y*80,p.z*80,p.u,p.v};
 for(int i=0;i<5;++i)if(!std::isfinite(values[i])||values[i]<(i<3?-32768:0)||values[i]>(i<3?32767:65535)||std::abs(values[i]-std::round(values[i]))>.002f)return {};
 if(p.flags>65535)return {};
 return PackedHorizonVertex{std::int16_t(std::lround(values[0])),std::int16_t(std::lround(values[1])),std::int16_t(std::lround(values[2])),std::uint16_t(std::lround(p.u)),std::uint16_t(std::lround(p.v)),std::uint16_t(p.flags)};
}
