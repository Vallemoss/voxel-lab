// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "LandscapeFields.hpp"
#include "NoiseFields.hpp"
#include <algorithm>
#include <cstdlib>
LandscapeFields sampleLandscapeFields(std::uint32_t seed,int x,int z,BiomeMode mode) {
 LandscapeFields f;
 f.continentalness=fractalNoise2D(seed^0x41917u,x,z,1024,3);
 f.erosion=gradientNoise2D(seed^0x716a1u,x,z,256);
 f.ridge=NoiseOne-std::abs(2*fractalNoise2D(seed^0x912abu,x,z,256,3)-NoiseOne);
 f.moisture=gradientNoise2D(seed^0x86151u,x,z,512)*255/NoiseOne;
 const int region=gradientNoise2D(seed^0xd711u,x,z,768);
 int t=std::clamp((region-26000)*256/14000,0,256);f.highlandWeight=t*t*(768-2*t)/(256*256);
 if(mode==BiomeMode::Plains)f.highlandWeight=0;
 if(mode==BiomeMode::Highlands)f.highlandWeight=256;
 const int coast=f.continentalness<28000?(f.continentalness-28000)/512:(f.continentalness-28000)/2048;
 const int detail=(fractalNoise2D(seed^0x1963u,x,z,64,3)-32768)/8192;
 const int relief=40+(NoiseOne-f.erosion)*60/NoiseOne;
 const int mountain=22+int(std::int64_t(f.ridge)*f.ridge*relief/NoiseOne/NoiseOne);
 f.height=coast+detail+mountain*f.highlandWeight/256;
 f.riverDistance=std::abs(gradientNoise2D(seed^0x1a23u,x,z,256)-32768);
 if(f.highlandWeight<96&&f.height<20&&f.riverDistance<6500){
  int bed=-3+int(std::int64_t(f.riverDistance)*f.riverDistance/2500000);
  f.height=std::min(f.height,bed);f.river=f.height<0&&coast>=0;
 }
 f.height=std::clamp(f.height,-200,200);f.ocean=f.height<0&&!f.river;
 f.temperature=std::clamp(80+gradientNoise2D(seed^0xc51u,x,z,1024)*140/NoiseOne-std::max(0,f.height)/2,0,255);
 return f;
}
