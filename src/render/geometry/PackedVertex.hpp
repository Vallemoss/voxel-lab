// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Mesh.hpp"
#include "render/materials/Atlas.hpp"
#include "world/Chunk.hpp"
#include <cstdint>

// 5 bits per axis, 2 UV bits, 3 normal bits and 8 material bits in one 32-bit word.
struct PackedVertex {std::uint32_t bits=0;};
static_assert(sizeof(PackedVertex)==4&&ChunkSize<=31&&AtlasActiveLayers<=256);
constexpr unsigned packedX(PackedVertex p){return p.bits&31u;}
constexpr unsigned packedY(PackedVertex p){return (p.bits>>5)&31u;}
constexpr unsigned packedZ(PackedVertex p){return (p.bits>>10)&31u;}
constexpr unsigned packedUV(PackedVertex p){return (p.bits>>15)&3u;}
constexpr unsigned packedNormal(PackedVertex p){return (p.bits>>17)&7u;}
constexpr unsigned packedMaterial(PackedVertex p){return (p.bits>>20)&255u;}
inline bool packVertex(const MeshVertex& source,PackedVertex& result){
 auto corner=[](float value,unsigned& out){
  if(!(value>=-.5f&&value<=ChunkSize-.5f))return false;
  out=static_cast<unsigned>(value+.5f);return static_cast<float>(out)-.5f==value;
 };
 const unsigned material=source.stone?3:source.material;
 if(source.normal>5||material>=AtlasActiveLayers||(source.u!=0&&source.u!=1)||(source.v!=0&&source.v!=1))return false;
 unsigned x=0,y=0,z=0;
 if(!corner(source.x,x)||!corner(source.y,y)||!corner(source.z,z))return false;
 result.bits=x|(y<<5)|(z<<10)|(static_cast<unsigned>(source.u)<<15)|(static_cast<unsigned>(source.v)<<16)|(unsigned(source.normal)<<17)|(material<<20);
 return true;
}
