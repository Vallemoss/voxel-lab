// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/torch/TorchGeometry.hpp"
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

namespace {int flameVolumeTest(){
 for(int type=11;type<16;++type)for(unsigned frame=0;frame<8;++frame){
  const auto t=static_cast<BlockType>(type);const auto anchor=torchFlameCenter(t);const auto vertices=buildTorchFlame(t,frame);
  assert(vertices.size()>=186*6&&vertices.size()<=259*6);
  double volume=0;float ymin=100,ymax=-100,xmin=100,xmax=-100,zmin=100,zmax=-100;
  for(std::size_t i=0;i<vertices.size();i+=3){
   const auto& a=vertices[i];const auto& b=vertices[i+1];const auto& c=vertices[i+2];
   const double nx=(b.y-a.y)*(c.z-a.z)-(b.z-a.z)*(c.y-a.y),ny=(b.z-a.z)*(c.x-a.x)-(b.x-a.x)*(c.z-a.z),nz=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
   const double length=std::sqrt(nx*nx+ny*ny+nz*nz);assert(length>1e-10&&(nx*a.nx+ny*a.ny+nz*a.nz)/length>.9999);
   volume+=(a.x*(b.y*c.z-b.z*c.y)-a.y*(b.x*c.z-b.z*c.x)+a.z*(b.x*c.y-b.y*c.x))/6.;
  }
  for(const auto& p:vertices){ymin=std::min(ymin,p.y);ymax=std::max(ymax,p.y);xmin=std::min(xmin,p.x);xmax=std::max(xmax,p.x);zmin=std::min(zmin,p.z);zmax=std::max(zmax,p.z);assert(p.u>0&&p.u<1&&p.v>0&&p.v<1);}
  assert(volume>.0001&&xmax-xmin>.2&&zmax-zmin>.2&&ymax-ymin>.28);
  assert(std::abs(ymin-(anchor[1]-.029f))<.000001f); // Every mount retains the authored world-up base.
  // Vertical ray through the attachment must meet actual head triangles above the flame foot.
  float head=-100;
  const auto body=buildTorchBody(t);
  for(std::size_t i=0;i<body.size();i+=3){const auto& a=body[i];const auto& b=body[i+1];const auto& c=body[i+2];if(a.ny<.5f)continue;
   const float d=(b.z-c.z)*(a.x-c.x)+(c.x-b.x)*(a.z-c.z);if(std::abs(d)<1e-8)continue;
   const float u=((b.z-c.z)*(anchor[0]-c.x)+(c.x-b.x)*(anchor[2]-c.z))/d,v=((c.z-a.z)*(anchor[0]-c.x)+(a.x-c.x)*(anchor[2]-c.z))/d;
   if(u>=-.0001&&v>=-.0001&&u+v<=1.0001)head=std::max(head,u*a.y+v*b.y+(1-u-v)*c.y);
  }
  assert(head-ymin>.02f&&head-ymin<.04f);
 }
 return 0;}const bool flameReg=test_harness::add("volumetric_flame_mount_contact_and_closed_winding",flameVolumeTest);}
