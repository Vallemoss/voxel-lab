// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "TestHarness.hpp"
#include "render/hud/HotbarLayout.hpp"
#include <cassert>
#include <array>
namespace {int layout(){
 for(auto size:std::array<std::array<int,2>,4>{{{1920,1080},{1280,720},{960,540},{640,360}}})for(int reserved:{0,180}){
  const auto bar=hotbarArea(size[0],size[1],reserved);const int usable=size[0]-reserved;
  assert(std::abs(bar.width-usable*.4)<=.5&&bar.x>=0&&bar.x+bar.width<=usable);
  assert(bar.y+bar.height<size[1]);
  for(unsigned slot=0;slot<9;++slot){
   const auto label=hotbarLabelArea(bar,slot,size[0],reserved);assert(label.x>=0&&label.x+label.width<=usable&&label.height>=40);
   const float center=bar.x+(166+124*slot)*(bar.width/1328.f);
   assert(std::abs(label.x+label.width*.5f-center)<=.51f);
  }
 }
 assert(hotbarArea(1920,1080).width==768&&hotbarArea(1280,720).width==512&&hotbarArea(960,540).width==384);
 assert(hotbarArea(343,540).scale==0&&hotbarArea(960,87).scale==0);
 return 0;}const bool reg=test_harness::add("responsive_hotbar_fraction_and_centered_labels",layout);}
