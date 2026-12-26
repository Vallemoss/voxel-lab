// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/TorchGeometry.hpp"
#include <cassert>
#include <cmath>
namespace {int geometryTest(){
 for(int t=11;t<16;++t){
  auto type=static_cast<BlockType>(t);auto v=buildTorchBody(type);assert(!v.empty()&&v.size()%36==0);
  auto box=torchBox(type);
  for(auto p:v){assert(p.u>0&&p.u<1&&p.v>0&&p.v<1);
   assert(p.x>=box.min[0]-.001&&p.x<=box.max[0]+.001);
   assert(p.y>=box.min[1]-.001&&p.y<=box.max[1]+.001);
   assert(p.z>=box.min[2]-.001&&p.z<=box.max[2]+.001);
  }
 }
 World w;ensureRegion(w,{-1,0,0});setBlock(w,-1,2,3,BlockType::TorchWest);
 auto a=gatherWorldTorches(w);assert(a.size()==1&&a[0].position.x==-1);
 return 0;}const bool reg=test_harness::add("torch_geometry_bounds_and_registry",geometryTest);}
