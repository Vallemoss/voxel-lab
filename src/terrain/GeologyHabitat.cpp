// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "GeologyHabitat.hpp"
#include "NoiseFields.hpp"
#include <algorithm>
#include <cstdlib>
int geologyPlantKind(std::uint32_t seed,int x,int z,int height,std::uint32_t hash,bool refined,bool coastal,int springs){
 const auto fields=sampleGeologyFields(seed,x,z,refined,coastal,coastal,springs!=0,springs==2?&DefaultSprings:nullptr);
 if(geologyWaterHeight(fields,height)>height||fields.riverDistance<11||fields.highlandWeight>(refined?240:224))return -1;
 if(refined){
  const int xx=int(std::min<std::int64_t>(std::int64_t(x)+4,INT32_MAX)),zz=int(std::min<std::int64_t>(std::int64_t(z)+4,INT32_MAX));
  const int slope=std::max(std::abs(sampleGeologyFields(seed,xx,z,true,coastal,coastal,springs!=0,springs==2?&DefaultSprings:nullptr).height-height),std::abs(sampleGeologyFields(seed,x,zz,true,coastal,coastal,springs!=0,springs==2?&DefaultSprings:nullptr).height-height));
  if(slope>10)return -1;
  const int patch=gradientNoise2D(seed^0x3518au,x,z,96)*255/NoiseOne;
  const int density=std::clamp(25+fields.moisture/3+patch/2-slope*9-fields.highlandWeight/6,0,150);
  if(patch<100||int((hash>>22)&255)>=density)return -1;
  if(fields.moisture>110&&fields.riverDistance<80&&slope<=4)return 1;
  if((hash>>18)%13==0&&gradientNoise2D(seed^0x7915u,x,z,192)>30000)return 2+(fields.lithology+fields.province)%3;
  return 0;
 }
 // Coherent 64-block habitat patches, modulated by moisture and resistant uplands.
 const int patch=gradientNoise2D(seed^0x3518au,x,z,64)*255/NoiseOne;
 const int density=fields.moisture/2+patch/2-fields.highlandWeight/4;
 if(density<95||int((hash>>22)&255)>density-70)return -1;
 if(fields.moisture>135&&fields.riverDistance<52)return 1; // humid bank, tall grass
 if((hash>>18)%11==0&&patch>125)return 2+(fields.lithology+fields.province)%3; // sparse habitat flower accent
 return 0;
}
