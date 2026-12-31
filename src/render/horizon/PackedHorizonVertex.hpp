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

// Exact tiles use four consecutive vertices per quad. Group them stably so
// every material pass can draw a subrange of the same index pattern.
inline constexpr std::array<unsigned,6> HorizonQuad{0,1,2,2,3,0};
struct PackedTile {
 std::vector<PackedHorizonVertex> vertices;
 std::array<std::size_t,3> indexCounts{};
};
inline std::optional<PackedTile> packExactTile(const HorizonMesh& mesh){
 const auto n=mesh.vertices.size();
 if(n%4||mesh.indices.size()!=n/4*6)return {};
 PackedTile out;
 auto pass=[](unsigned flags){
  const auto layer=(flags>>3)&255u;
  return layer==14?2u:layer==15?1u:0u;
 };
 for(std::size_t i=0;i<n;i+=4){
  for(std::size_t k=0;k<6;++k)
   if(mesh.indices[i/4*6+k]!=i+HorizonQuad[k])return {};
  out.indexCounts[pass(mesh.vertices[i].flags)]+=6;
 }
 const auto lava=out.indexCounts[0]/6*4;
 std::array<std::size_t,3> cursor{0,lava,lava+out.indexCounts[1]/6*4};
 out.vertices.resize(n);
 for(std::size_t i=0;i<n;i+=4){
  const auto bucket=pass(mesh.vertices[i].flags);
  for(auto k=i;k<i+4;++k){
   const auto packed=packHorizonVertex(mesh.vertices[k]);
   if(!packed||pass(packed->flags)!=bucket)return {};
   out.vertices[cursor[bucket]++]=*packed;
  }
 }
 return out;
}
