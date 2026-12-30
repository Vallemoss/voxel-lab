// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "GeologySoil.hpp"
#include "GeologyFields.hpp"
#include "NoiseFields.hpp"
#include <array>
#include <algorithm>
#include <cstdlib>
GeologySoil sampleGeologySoil(const TerrainSettings& s,int x,int z,int height){
 GeologySoil soil;auto f=sampleGeologyFields(s,x,z);soil.lithology=f.lithology;
 soil.perched=f.perched;
 soil.aquiferTop=f.aquiferTop;
 soil.aquiferBottom=f.aquiferBottom;soil.fallBase=f.fallBase;soil.recess=f.recess;
 for(auto d:std::array<std::array<int,2>,4>{{{4,0},{-4,0},{0,4},{0,-4}}}){
  int xx=int(std::clamp<std::int64_t>(std::int64_t(x)+d[0],INT32_MIN,INT32_MAX)),zz=int(std::clamp<std::int64_t>(std::int64_t(z)+d[1],INT32_MIN,INT32_MAX));
  int h=height;sampleTerrainHeight(s,xx,zz,h);soil.slope=std::max(soil.slope,std::abs(h-height));soil.curvature+=h-height;
 }
 // Concave depositional hollows retain deeper soil; resistant lithology and steep/convex
 // surfaces lose it. No absolute elevation threshold or independent per-voxel speckle.
 soil.deposition=std::clamp(soil.curvature/3, -2,3);
 soil.depth=std::clamp(7+soil.deposition+f.moisture/100-soil.slope-soil.lithology,0,7);
 if(isRefinedGeology(s.profile))soil.depth=std::clamp(7+soil.deposition+f.moisture/100-soil.slope*3/4-soil.lithology,0,9);
 soil.waterHeight=geologyWaterHeight(f,height);
 soil.surface=soil.depth==0?BlockType::Stone:BlockType::Grass;
 if(hasOakStands(s.profile)){
  const int exposure=std::max(0,height-84)/18+soil.slope+std::max(0,-soil.curvature/4);
  soil.depth=std::clamp(6+f.moisture/60+soil.deposition-exposure,0,9);
  soil.surface=soil.depth==0?BlockType::Stone:soil.depth==1?BlockType::Gravel:BlockType::Grass;
 }
 if(soil.waterHeight>height){soil.depth=std::max(2,soil.depth);soil.surface=f.lithology==0?BlockType::Sand:BlockType::Gravel;}
 if(hasCoast(s.profile)){
  // Transported gravel collects on shallow bars. Colluvium occupies a few
  // concave slope toes, not every transition from bare rock to turf.
  const int sediment=gradientNoise2D(s.seed^0xe3175u,x,z,36);
  const bool submerged=soil.waterHeight>height;
  const bool beach=height<=1 && f.waterY==0;
  const bool bar=!f.ocean && f.bankDistance<=5 && height<=f.waterY+1;
  const bool apron=soil.slope>=3 && soil.slope<=7 && soil.curvature>=4 &&
                   soil.depth<=3 && sediment>40700;
  const bool gravel=(bar && sediment>(submerged?26100:33100)) || apron;
  if(f.bar){
   soil.depth=2+f.bar/2;
   soil.surface=f.bar>=3 && sediment>36000?BlockType::Gravel:BlockType::Sand;
  }else if(gravel || submerged || beach){
   soil.depth=gravel?2:3;
   soil.surface=gravel?BlockType::Gravel:BlockType::Sand;
  }else{
   soil.surface=soil.depth==0?BlockType::Stone:BlockType::Grass;
  }
 }
 if(f.wetRock){
  soil.depth=0;
  soil.surface=BlockType::Stone;
  soil.springVent=f.springVent && height==f.waterY+3;
  if(gradientNoise2D(s.seed^0x71a5u,x,z,4)>29400)soil.surface=BlockType::MossyStone;
 }
 return soil;
}
BlockType geologySoilLayer(const GeologySoil& soil,int y,int height){
 if(y>height)return BlockType::Air;
 if(soil.perched && y==soil.aquiferBottom-1)return BlockType::MossyStone;
 if(y<=soil.aquiferTop && y>=soil.aquiferBottom)return BlockType::Water;
 if(soil.recess!=-300 && y>=soil.recess && y<=height-2)return BlockType::Air;
 if(y==height)return soil.surface;
 if(soil.springVent){
  // Keep a solid roof, one air cell, two wet cells and a sealed floor.
  if(y==height-2)return BlockType::Air;
  if(y==height-3 || y==height-4)return BlockType::Water;
  if(y==height-1 || y==height-5)return BlockType::MossyStone;
 }
 return height-y<soil.depth?(soil.surface==BlockType::Sand?BlockType::Sand:soil.surface==BlockType::Gravel?BlockType::Gravel:BlockType::Dirt):BlockType::Stone;
}
