// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/TorchGeometry.hpp"
#include <cassert>
#include <cmath>
namespace {int geometryTest(){
 for(int t=11;t<16;++t){
  auto type=static_cast<BlockType>(t);auto v=buildTorchBody(type);assert(v.size()==(type==BlockType::Torch?67u:85u)*6);
  for(std::size_t i=0;i<v.size();i+=3){
   const auto& p=v[i];const auto& q=v[i+1];const auto& r=v[i+2];
   const float ax=q.x-p.x,ay=q.y-p.y,az=q.z-p.z,bx=r.x-p.x,by=r.y-p.y,bz=r.z-p.z;
   const float nx=ay*bz-az*by,ny=az*bx-ax*bz,nz=ax*by-ay*bx,length=std::sqrt(nx*nx+ny*ny+nz*nz);
   assert(length>1e-8f);
   for(int j=0;j<3;++j){const auto& n=v[i+j];assert(std::abs(n.nx*n.nx+n.ny*n.ny+n.nz*n.nz-1)<.0001f);assert((nx*n.nx+ny*n.ny+nz*n.nz)/length>.9999f);}
  }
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

namespace {int heldFramingTest(){
 const auto b=torchVisualBounds();assert(b.max[1]>.59f&&b.min[1]==-.5f);
 for(auto size:std::array<std::array<int,2>,5>{{{960,540},{640,360},{1920,1080},{360,640},{320,480}}}){
  const auto p=torchHeldPose(size[0],size[1]);const float angle=p.rollDegrees*3.14159265358979323846f/180,c=std::cos(angle),s=std::sin(angle),t=std::tan(22.5f*3.14159265358979323846f/180),aspect=float(size[0])/size[1];
  for(int i=0;i<8;++i){
   const float x=(i&1)?b.max[0]:b.min[0],y=(i&2)?b.max[1]:b.min[1],z=((i&4)?b.max[2]:b.min[2])*p.scale+p.z;
   const float nx=((c*x-s*y)*p.scale+p.x)/(-z*t*aspect),ny=((s*x+c*y)*p.scale+p.y)/(-z*t);
   assert(nx>=-.851f&&nx<=.851f&&ny>=-.781f&&ny<=.851f);
  }
 }
 return 0;}const bool heldReg=test_harness::add("held_torch_complete_visual_bounds_fit_aspects",heldFramingTest);}
