// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "NoiseFields.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
namespace {
std::uint32_t mix(std::uint32_t n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
struct Axis{std::int64_t cell;int fraction;};
Axis split(std::int64_t p,int scale){auto c=p/scale,r=p%scale;if(r<0){--c;r+=scale;}return {c,int(r*NoiseOne/scale)};}
int fade(int t){const auto t2=std::int64_t(t)*t/NoiseOne,t3=t2*t/NoiseOne;return int(t3*(6*t2-15*t+10*NoiseOne)/NoiseOne);}
int lerp(int a,int b,int w){return a+int(std::int64_t(b-a)*w/NoiseOne);}
std::uint32_t corner(std::uint32_t seed,std::int64_t x,std::int64_t y,std::int64_t z){return mix(seed^mix(std::uint32_t(x))^mix(std::uint32_t(y)+0x693fa5bu)^mix(std::uint32_t(z)+0xb71ad23u));}
constexpr std::array<std::array<int,3>,12> gradients{{{1,1,0},{-1,1,0},{1,-1,0},{-1,-1,0},{1,0,1},{-1,0,1},{1,0,-1},{-1,0,-1},{0,1,1},{0,-1,1},{0,1,-1},{0,-1,-1}}};
}
int gradientNoise3D(std::uint32_t seed,int x,int y,int z,int spacing) {
 if(spacing<2||spacing>65536)return NoiseOne/2;
 auto a=split(std::int64_t(x)+(mix(seed)&4095u),spacing);
 auto b=split(std::int64_t(y)+(mix(seed^17u)&4095u),spacing);
 auto c=split(std::int64_t(z)+(mix(seed^31u)&4095u),spacing);
 int yz[2][2]{};
 for(int iz=0;iz<2;++iz)for(int iy=0;iy<2;++iy){
  int values[2]{};
  for(int ix=0;ix<2;++ix){auto g=gradients[corner(seed,a.cell+ix,b.cell+iy,c.cell+iz)%gradients.size()];values[ix]=g[0]*(a.fraction-ix*NoiseOne)+g[1]*(b.fraction-iy*NoiseOne)+g[2]*(c.fraction-iz*NoiseOne);}
  yz[iz][iy]=lerp(values[0],values[1],fade(a.fraction));
 }
 const int value=lerp(lerp(yz[0][0],yz[0][1],fade(b.fraction)),lerp(yz[1][0],yz[1][1],fade(b.fraction)),fade(c.fraction));
 return std::clamp(NoiseOne/2+value/2,0,NoiseOne-1);
}
int gradientNoise2D(std::uint32_t seed,int x,int z,int spacing){return gradientNoise3D(seed,x,0,z,spacing);}
int fractalNoise2D(std::uint32_t seed,int x,int z,int spacing,int octaves) {
 if(octaves<1||octaves>8||spacing<2||spacing>65536)return NoiseOne/2;
 std::int64_t sum=0,weights=0;int weight=256;
 for(int i=0;i<octaves;++i){sum+=std::int64_t(gradientNoise2D(seed^std::uint32_t(i)*0x9e3779b9u,x,z,std::max(2,spacing>>i)))*weight;weights+=weight;weight=std::max(1,weight/2);}
 return int(sum/weights);
}
