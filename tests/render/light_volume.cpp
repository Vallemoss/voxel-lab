// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/LightVolume.hpp"
#include <cassert>
#include <limits>
namespace {int lightTest(){
 bool source=true;
 const LightRead read=[&](GridPosition p)->BlockQuery {
  if(p.x==0)return {BlockQueryStatus::Available,BlockType::Stone};
  if(source&&p.x==-2&&p.y==0&&p.z==0)return {BlockQueryStatus::Available,BlockType::Torch};
  return {BlockQueryStatus::Available,BlockType::Air};
 };
 const SkyRead sealed=[](int,int){return 200;};
 auto a=buildLightVolume({-16,-16,-16},read,sealed);
 assert(a.sample({-2,0,0})[1]==15&&a.sample({-3,0,0})[1]==14);
 assert(a.sample({1,0,0})[1]==0&&a.sample({-2,0,0})[0]==0);
 source=false;auto b=buildLightVolume({-16,-16,-16},read,sealed);assert(b.sample({-2,0,0})[1]==0);
 auto c=buildLightVolume({-16,-16,-16},read,sealed,GridPosition{-2,0,0});assert(c.sample({-3,0,0})[1]==14);
 auto d=buildLightVolume({-16,-16,-16},read,[](int,int){return -100;});assert(d.sample({-2,0,0})[0]==15);
 auto unknown=buildLightVolume({-16,-16,-16},[](GridPosition){return BlockQuery{};},sealed,GridPosition{0,0,0});
 assert(unknown.sample({0,0,0})[1]==0&&a.sample({100,0,0})==LightPixel{});
 assert(a.propagationSteps<LightCellCount*16);
 return 0;}const bool reg=test_harness::add("occluded_sky_rgb_light_and_removal",lightTest);}
