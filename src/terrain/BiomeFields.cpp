// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BiomeFields.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
namespace {
struct Axis {std::int64_t cell,local;};
Axis split(int value,int spacing){std::int64_t cell=std::int64_t(value)/spacing,local=std::int64_t(value)%spacing;if(local<0){--cell;local+=spacing;}return {cell,local};}
std::uint32_t hash(std::uint32_t seed,std::int64_t x,std::int64_t z){
 std::uint32_t v=seed^std::uint32_t(x)*0x9e3779b9u^std::uint32_t(z)*0x85ebca6bu;v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
int noise(std::uint32_t seed,int x,int z,int spacing){
 const auto a=split(x,spacing),b=split(z,spacing);
 const std::int64_t scale=std::int64_t(spacing)*spacing*spacing;
 auto weight=[&](auto n){return n*n*(3*spacing-2*n);};const auto wx=weight(a.local),wz=weight(b.local);
 auto row=[&](auto zz){return std::int64_t(hash(seed,a.cell,zz)>>24)*(scale-wx)+std::int64_t(hash(seed,a.cell+1,zz)>>24)*wx;};
 return int((row(b.cell)*(scale-wz)+row(b.cell+1)*wz)/(scale*scale));
}
}
BiomeFields sampleBiomeFields(std::uint32_t seed,int x,int z,BiomeMode mode){
 BiomeFields result;int t=std::clamp((noise(seed^0x9e217u,x,z,512)-96)*4,0,256);
 int weight=t*t*(768-2*t)/(256*256);
 if(mode==BiomeMode::Plains)weight=0;
 if(mode==BiomeMode::Highlands)weight=256;
 const int drainage=noise(seed^0x13789u,x,z,128);
 result.drySwale=std::abs(drainage-128)<12&&weight<96;
 int plain=6+(noise(seed^0x4785u,x,z,128)-128)/14+(noise(seed^0xc117u,x,z,32)-128)/48-(result.drySwale?2:0);
 int ridge=noise(seed^0x7153u,x,z,64);ridge=2*std::min(ridge,255-ridge);
 int high=36+ridge*72/255+(noise(seed^0x31f5u,x,z,16)-128)/32;
 const auto a=split(x,64),b=split(z,64);const auto code=hash(seed^0x88a5u,a.cell,b.cell);
 int dx=int(a.local)-(16+int(code%33)),dz=int(b.local)-(16+int((code>>8)%33));
 const int distance=dx*dx+dz*dz;
 if(weight>192&&(code&3u)==0)for(int radius=1;radius<=5;++radius)if(distance<radius*radius){result.outcropHeight=6-radius;break;}
 const int ex=int(a.local)-(8+int((code>>4)%49)),ez=int(b.local)-(8+int((code>>16)%49));
 result.entranceCandidate=(code&15u)==1&&ex*ex+ez*ez<=4;
 result.highlandWeight=weight;result.biome=weight>=128?SurfaceBiome::Highlands:SurfaceBiome::Plains;
 result.height=(plain*(256-weight)+high*weight)/256+result.outcropHeight;
 result.moisture=noise(seed^0x8271u,x,z,256);
 result.temperature=std::clamp(112+noise(seed^0x12891u,x,z,256)/2-result.height/2,0,255);
 return result;
}
const char* surfaceBiomeName(SurfaceBiome biome){return biome==SurfaceBiome::Plains?"plains":"highlands";}
