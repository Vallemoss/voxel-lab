// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "GeologyHabitat.hpp"
#include "NoiseFields.hpp"
int geologyPlantKind(std::uint32_t seed,int x,int z,int height,std::uint32_t hash){
 const auto fields=sampleGeologyFields(seed,x,z);
 if(geologyWaterHeight(fields,height)>height||fields.riverDistance<11||fields.highlandWeight>224)return -1;
 // Coherent 64-block habitat patches, modulated by moisture and resistant uplands.
 const int patch=gradientNoise2D(seed^0x3518au,x,z,64)*255/NoiseOne;
 const int density=fields.moisture/2+patch/2-fields.highlandWeight/4;
 if(density<95||int((hash>>22)&255)>density-70)return -1;
 if(fields.moisture>135&&fields.riverDistance<52)return 1; // humid bank, tall grass
 if((hash>>18)%11==0&&patch>125)return 2+(fields.lithology+fields.province)%3; // sparse habitat flower accent
 return 0;
}
