// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "TorchSmoke.hpp"
#include <algorithm>
#include <cmath>
namespace {
std::uint32_t hash(std::uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
float smooth(float a,float b,float x){x=std::clamp((x-a)/(b-a),0.f,1.f);return x*x*(3-2*x);}
}
TorchSmokeBatch gatherTorchSmoke(std::span<const TorchInstance> source,std::array<double,3> eye,double seconds,unsigned limit,unsigned sourceLimit){
 sourceLimit=std::min(sourceLimit,SmokeSourceLimit);
 TorchSmokeBatch out;if(!std::isfinite(seconds)||seconds<0)return out;
 for(double p:eye)if(!std::isfinite(p))return out;
 struct Candidate {std::size_t index;double distance;};std::array<Candidate,SmokeSourceLimit> nearest{};unsigned count=0;
 for(std::size_t i=0;i<source.size();++i){
  if(!isTorch(source[i].type))continue;
  const auto p=source[i].position;double d=std::pow(p.x-eye[0],2)+std::pow(p.y-eye[1],2)+std::pow(p.z-eye[2],2);
  if(d>SmokeDistance*SmokeDistance)continue;
  unsigned at=0;while(at<count&&nearest[at].distance<=d)++at;if(at>=sourceLimit)continue;
  for(unsigned j=std::min(count,SmokeSourceLimit-1);j>at;--j)nearest[j]=nearest[j-1];
  nearest[at]={i,d};count=std::min(count+1,sourceLimit);
 }
 limit=std::min(limit,SmokeParticleLimit);
 for(unsigned n=0;n<count&&out.count<limit;++n){
  const auto& torch=source[nearest[n].index];const auto p=torch.position;
  const auto h=hash(std::uint32_t(p.x)^hash(std::uint32_t(p.y))^hash(std::uint32_t(p.z)+0x9e3779b9u)^std::uint32_t(torch.type));
  const double interval=.52+(h%1001)/1000.*.26,phase=((h>>11)%1001)/1000.*interval;
  const double latest=std::floor((seconds+phase)/interval)*interval-phase;
  const auto anchor=torchFlameCenter(torch.type);bool live=false;
  for(unsigned previous=0;previous<2&&out.count<limit;++previous){
   const double age=seconds-(latest-previous*interval);if(age<0||age>=SmokeLifetime)continue;
   const float t=float(age/SmokeLifetime),envelope=smooth(0,.08f,float(age))*(1-smooth(.43f,float(SmokeLifetime),float(age)));
   if(envelope<=0)continue;
   const double angle=(h%6283)*.001;
   TorchSmokeParticle particle{{p.x+anchor[0]+std::cos(angle)*.065*t,p.y+anchor[1]+.336+.28*t,p.z+anchor[2]+std::sin(angle)*.065*t},.112f+.092f*t,envelope*(1-smooth(20,24,float(std::sqrt(nearest[n].distance)))),std::min(3u,unsigned(t*4)),0};
   for(int c=0;c<3;++c)particle.distanceSquared+=std::pow(particle.position[c]-eye[c],2);
   out.particles[out.count++]=particle;live=true;
  }
  if(live)++out.sources;
 }
 std::sort(out.particles.begin(),out.particles.begin()+out.count,[](const auto& a,const auto& b){return a.distanceSquared>b.distanceSquared;});return out;
}
