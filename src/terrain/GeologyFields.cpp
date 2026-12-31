// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "GeologyFields.hpp"
#include "NoiseFields.hpp"
#include "CoastalChart.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
namespace {
std::int64_t divide(std::int64_t p,int scale){auto q=p/scale;if(p%scale<0)--q;return q;}
std::uint32_t mix(std::uint32_t n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
std::uint32_t hash(std::uint32_t seed,std::int64_t x,std::int64_t z){return mix(seed^mix(std::uint32_t(x))^mix(std::uint32_t(z)+0xb71ad23u));}
int smooth(int t){t=std::clamp(t,0,256);return t*t*(768-2*t)/(256*256);}

GeologyFields upland(unsigned seed,int x,int z,bool refined,bool modern){
 GeologyFields f;
 const int region=gradientNoise2D(seed^0x56193u,x,z,2048);
 f.highlandWeight=smooth((region-22000)*256/22000);
 f.province=f.highlandWeight<80?0:f.highlandWeight<192?1:2;
 f.lithology=gradientNoise2D(seed^0x831c1u,x,z,768)*3/NoiseOne;
 f.moisture=std::clamp(gradientNoise2D(seed^0x8a615u,x,z,512)*255/NoiseOne,0,255);
 const int ridge=NoiseOne-std::abs(2*fractalNoise2D(seed^0x72a91u,x,z,512,3)-NoiseOne);
 const int hills=(fractalNoise2D(seed^0x49311u,x,z,192,3)-32768)/2600;
 const int broad=(gradientNoise2D(seed^0x18173u,x,z,1024)-32768)/3200;
 // Continuous province blends: low rolling foothills and long folded crests, no height bands.
 const int relief=refined?8+int(std::int64_t(ridge)*ridge/NoiseOne*ridge*110/NoiseOne/NoiseOne):18+int(std::int64_t(ridge)*ridge*88/NoiseOne/NoiseOne);
 f.height=refined?44+broad+hills*(128+f.highlandWeight)/256+relief*f.highlandWeight/256:56+broad+hills+relief*f.highlandWeight/256;
 if(modern){
  const int spur=(gradientNoise2D(seed^0x3741u,x,z,72)-32768)/2700;
  f.height+=spur*f.highlandWeight/256;
 }
 return f;
}

// The downstream pool always meets the existing network at the same level.
bool waterfall(GeologyFields& f,const drainage::Headwater& h,const SpringRules& r,SpringSize size,bool mountain){
 const int up=int(h.upstream),base=h.table;
 const double side=std::abs(h.across);
 const bool steps=f.fallKind==3, broad=f.fallKind==4;
 // Three weirs, each followed by a four-cell landing basin.
 const int stage=steps?std::clamp((up-4)/5,0,2):0;
 const int crest=steps?4+5*stage:6;
 const double width=.5*std::min(r.width,size.discharge+1)+.05;
 const double pool=std::hypot(side,(up-4)*.75)
     +(mountain?.55*std::sin(.73*h.across+.65*up+h.phase):0.);
 const int landing=base+(steps?r.height*stage/3:0);
 const int top=base+(steps?r.height*(stage+1)/3:r.height);
 const int lane=int(std::round(side));
 const int span=1+std::min(4,r.width+size.discharge/2);
 // Taper the feeder above the lip and break up straight pool edges.
 const double taper=mountain?std::clamp((up-crest-1.)/8.,0.,1.):0.;
 const double bend=.62*taper*std::sin(h.phase+up*.53);
 const double feeder=std::abs(h.across-bend);
 const bool channel=broad?(mountain?feeder<span+.5-taper*(span-1.5):lane<=span):
     feeder<=width+taper*(.78+.35*std::sin(.65*up+h.phase));
 const bool curtainLane=broad?channel&&lane!=1:channel;
 const bool curtain=up==crest && curtainLane;
 const bool inlet=up>crest && up<=17 && (channel ||
     (steps && stage<2 && std::hypot(side,double(up-crest-3))<std::min(3,size.radius)));
 const bool spring=up>=17 && up<=19 && channel;
 // Incise a short hanging valley into an existing high tributary.
 // The first landing widens and deepens with discharge and drop.
 f.hanging=r.catchments && h.basin.tributary && r.height>=24;
 const int scour=f.hanging?std::min(3,(r.height+size.discharge*6)/16):0;
 const bool basin=up<crest && (pool<size.radius+scour || side<1.4 || (broad && lane<=span && up>=3));
 if(curtain||inlet||basin||spring){
  f.drainageCandidate=true;
  f.riverDistance=0;
  f.wetRock=true;
  f.waterY=basin?base:top;
  f.height=(basin||curtain)?landing-r.plunge:top-(steps&&stage<2?r.plunge:2);
  if((basin || curtain) && stage==0 && pool<size.radius)
   f.height-=scour;
  f.springVent=spring;
  if(spring)f.height=top+3;
  if(curtain)f.fallBase=landing;
  if(f.fallKind==1 && inlet && up<=crest+r.ledge)f.recess=base+1;
  return true;
 }
 // Keep the plunge pool open downstream. Feather the escarpment into dry rock.
 if(up<crest && f.drainageCandidate)return false;
 if(mountain){
  // Vary the rock line along each bank. Seal the upstream end of the vent.
  const double shoulder=std::sin(.73*h.across+h.phase)+std::sin(.47*up-h.phase);
  const int freeboard=1+int(std::round(1.5+.75*shoulder));
  const int lip=up>=crest ? top+freeboard+(up>=17?2:0) : base+1;
  if(side<=span+1 || (steps && side<=4.) || side<=width+2.5)f.height=std::max(f.height,lip);
  if(f.hanging && up>crest && up<17){
   const double sideRise=std::max(0.,side-width);
   const int bench=top+2+int(.22*sideRise*sideRise);
   const double blend=std::clamp((11.-side)/4.,0.,1.)*
                      std::clamp((up-crest)/3.,0.,1.)*std::clamp((17.-up)/3.,0.,1.);
   f.height-=int(blend*std::max(0,f.height-std::max(lip,bench)));
  }
  f.drainageCandidate=false;
  f.wetRock=side<=width+size.damp+.7*shoulder;
  return true;
 }
 const double rim=std::clamp((12.-side)/7.,0.,1.)*std::clamp((22.-up)/3.,0.,1.);
 const int lip=up>=crest?top+1+(up>=17?2:0):base+1;
 f.height=std::max(f.height,int(std::round(f.height+(lip-f.height)*rim)));
 f.drainageCandidate=false;
 f.wetRock=side<width+size.damp;
 return true;
}

unsigned springRoll(const drainage::Headwater& h){
 return mix(unsigned(std::round(h.phase*100))+0xf127u);
}

int supportedDrop(const drainage::Headwater& h,const SpringRules& rules,unsigned roll){
 if(h.support<24 || int((roll>>8)%100)>=rules.fallChance)return 0;
 return std::min({rules.height,h.support,16+int((roll>>20)%33)});
}

// A saturated contact feeds the vent from below. A narrow seam in
// sediments and a wider fracture in rock share the same outlet head.
void feedSpring(GeologyFields& f,const drainage::Headwater& h,SpringSize size,bool catchments,bool joints){
 const int vent=2*(size.radius+2*f.springSize)+3;
 const double run=h.upstream-vent;
 if(run<0)return;
 const double across=h.across-.8*std::sin(h.phase+.27*h.upstream);
 const double side=std::abs(across);
 const double length=7.+size.discharge+h.recharge/32;
 const double width=h.lithology==0?.75:1.2+.65*size.discharge+h.recharge/96.;
 const double dist=std::hypot(side/width,(run-.6*length)/(.48*length));
 const bool neck=f.springVent || (run<=length*.65 && side<=1.05);
 // Cover at least one dry neighbour even at the narrow, curved tip.
 // Class 1 represents a soluble bed. Two joint sets diverge from the
 // saturated trunk and remain at least two cells wide at their tips.
 const bool carbonate=joints && catchments && h.lithology==1;
 const double preferred=h.basin.aspect==0?1.:h.basin.aspect;
 const double fork=std::max(0.,run-4.);
 const double offset=across*preferred;
 const bool joint=carbonate && run>=4 && run<=length &&
     (std::abs(offset-.58*fork)<=1.1 ||
      (run<=length*.9 && std::abs(offset+.49*fork)<=1.05));
 if(side>(carbonate?std::max(width+3.,.58*fork+4.):width+3.) || run>length+4)return;
 f.sealY=h.table-12;
 f.sourceZone=true;
 if(run<=1 && !f.springVent)return;
 if(catchments && !h.contactSafe && !f.springVent)return;
 if(!neck && dist>1. && !joint)return;
 f.branch=joint && dist>1.;
 f.aquiferTop=h.table-(run<=1?1:2);
 if(catchments && run>1){
  // The saturated contact climbs inland. A continuous bottom interval
  // keeps successive columns connected even where cover limits the head.
  const int resistance=h.lithology==0?2:1;
  const int rise=std::clamp((h.basin.relief+h.recharge/5)*resistance/28,1,6);
  const int head=h.table-1+int(std::min(1.,(run-1.)/length)*rise);
  f.aquiferTop=std::clamp(head,h.table-2,std::max(h.table-2,f.height-2));
 }
 f.aquiferBottom=h.table-3-int(std::max(0.,1.-dist)*width);
}

// A low-permeability shelf intercepts infiltration above the valley.
// Only extend beneath cover. The existing open vent supplies the outlet.
void perchedSpring(GeologyFields& f,const drainage::Headwater& h,int top){
 const double run=h.upstream-19;
 if(run< -2 || run>18)return;
 const double span=1.4+h.recharge/110.;
 const double offset=h.across-h.basin.aspect*.12*std::max(0.,run);
 if(std::abs(offset)>span+7.)return;
 f.sealY=std::min(f.sealY,top-7);
 // Keep the low-permeability roof intact where the uphill face recedes.
 if(run>=0 && !f.springVent && !f.drainageCandidate){
  const double apron=std::min(18.-run,span+7.-std::abs(offset));
  const int cover=top+2-int(std::max(0.,5.-apron)*std::max(0.,5.-apron)*1.6);
  f.height=std::max(f.height,cover);
 }
 if(!f.springVent && (!h.contactSafe || run<1 || std::hypot(offset/span,(run-5.)/7.)>1.))return;
 if(f.height<top+2 || (f.drainageCandidate && !f.springVent))return;
 f.sourceZone=true;
 f.perched=true;
 f.aquiferBottom=top-1;
 f.aquiferTop=top;
}

// A pool widens behind its narrow outlet. The rear fissure stays at the
// pool datum, even when a nearby reach crosses a different terrace.
void springPool(GeologyFields& f,const drainage::Headwater& h,SpringSize size,int grade,bool seeps){
 const int radius=size.radius+f.springSize*2;
 const double up=h.upstream;
 const int vent=2*radius+3;
 const double center=.8*std::sin(h.phase+.27*up);
 const double side=std::abs(h.across-center);
 const double shore=std::hypot(side,(up-radius-1)*.92)-radius
                    +.36*std::sin(h.phase+h.across*.74+.38*up);
 const double edge=up<=vent+1?std::min(shore,side-(1.+.25*size.discharge)):shore;
 // Guard the outer edge of a damp finger against adjacent cave carving.
 if(seeps && edge<9. && up<vent)f.sealY=std::min(f.sealY,h.table-10);
 if(edge>6)return;
 f.sourceZone=true;
 f.waterY=h.table;
 f.sealY=h.table-10;
 // Intersect moist banks with the pool datum in short lateral fingers.
 const double bankSide=h.across<center?-1.:1.;
 const double seepAxis=radius+1.+bankSide*radius*.35*std::cos(h.phase);
 const double width=.65+std::max(0,h.recharge-120)/110.;
 const bool active=seeps && h.recharge>120 && up>=2 && up<vent-2 &&
     (h.recharge>156 || bankSide==(h.basin.aspect<0?-1.:1.));
 const double margin=std::abs(up-seepAxis)/width+edge/4.5;
 if(active && edge>=0 && margin<=1.){
  f.seep=true;
  f.wetRock=true;
  f.drainageCandidate=true;
  f.height=h.table-1;
  f.bankDistance=-1;
  f.riverDistance=0;
 }else if(edge<0){
  f.springVent=up>=vent;
  f.drainageCandidate=true;
  // Grade deepens the downstream bed while the free surface stays level.
  const int scour=up<=radius && grade>0?1:0;
  f.height=h.table+(f.springVent?3:-2-scour-std::clamp(int(-shore*.6),0,2+f.springSize));
  f.wetRock=f.springVent || shore>=-1.;
  f.riverDistance=0;
  f.bankDistance=int(std::floor(edge));
 }else{
  const int lip=h.table+1+int(edge*.2);
  f.height=std::max(lip,lip+(f.height-lip)*smooth(int(edge*256/6))/256);
  f.wetRock=edge<size.damp*.5 || (active && margin<=1.55);
  if(active && margin>1. && margin<=1.55){
   f.aquiferBottom=h.table-2;
   f.aquiferTop=h.table-1;
  }
 }
}

// An upland basin spills into the same feeder as a rock vent. The
// shoulder is feathered back to the unmodified upland beyond the shore.
void headLake(GeologyFields& f,const drainage::Headwater& h,SpringSize size,int top,int relief,bool routed){
 const double up=h.upstream;
 const double radius=10.+size.radius;
 const double along=up-35.;
 const double bend=std::clamp((up-18.)/16.,0.,1.)*1.45*std::sin(.18*up+h.phase);
 const double side=std::abs(h.across-bend);
 // Extend into hollows and retreat from spurs before cutting the basin.
 const double contour=std::clamp(relief*.24,-3.5,3.5);
 const double shore=std::hypot(.94*side,along)-radius+contour+
     .8*std::sin(.49*h.across+.23*up+h.phase)+.5*std::cos(.49*up-h.phase);
 double edge=shore;
 if(up<=35){
  const double arch=std::sin((up-18.)*3.141592653589793/17.);
  const double axis=routed?h.basin.saddle*arch:bend;
  edge=std::min(shore,std::abs(h.across-axis)-(1.2+.26*size.discharge));
 }else if(routed){
  const double t=std::clamp(along/20.,0.,1.);
  const double axis=h.basin.inlet*t+.9*std::sin(t*5.+h.phase);
  const double feeder=std::hypot(h.across-axis,std::max(0.,up-56.))-1.35;
  edge=std::min(shore,feeder);
  f.inlet=shore>=0 && feeder<0;
 }
 if(edge>7.)return;
 f.sourceZone=true;
 f.sealY=top-14;
 f.waterY=top;
 if(edge<0){
  f.lake=true;
  f.drainageCandidate=true;
  f.height=top-2-std::clamp(int(-shore*.48),0,8);
  f.riverDistance=0;
  f.bankDistance=int(std::floor(edge));
  f.wetRock=shore>-.6;
 }else{
  const int rim=top+1+int(edge*.23);
  f.height=std::max(rim,rim+(f.height-rim)*smooth(int(edge*256/7))/256);
  f.wetRock=edge<1.25;
  f.drainageCandidate=false;
 }
}

// The local water table emerges through a short rock fissure. Blend the
// uphill lip into the existing valley without damming another channel.
void shapeSpring(GeologyFields& f,const drainage::Headwater& h,const SpringRules* rules,bool mountain,int uncut){
 const auto roll=springRoll(h);
 f.springSize=rules?rules->select(roll):-1;
 if(rules && f.springSize<0)return;
 if(rules && rules->catchments && rules->groundwater)f.recharge=h.recharge;
 const SpringSize size=rules?rules->sizes[f.springSize]:SpringSize{1,2,4,2};
 const double up=h.upstream;
 const int grade=rules?std::clamp((h.rise+h.rock)*rules->grade/100,0,mountain?1:4):0;
 const int dropHeight=mountain?supportedDrop(h,*rules,roll):0;
 const bool chosen=mountain?dropHeight>0:rules && int((roll>>8)%100)<rules->fallChance && h.rise+h.rock>=1;
 if(mountain){
  const double side=std::abs(h.across);
  // Extend the seal past the downstream edge of the plunge pool.
  if(side<=12 && up>=-10 && up<=22)f.sealY=h.table-10;
 }
 const bool lake=mountain && rules->adaptive && chosen && h.lakeSupport>=dropHeight &&
                 int(mix(roll^0xe3651u)%100)<rules->lakeChance;
 const bool perched=chosen && !lake && mountain && rules->catchments && rules->groundwater && rules->perched;
 if(perched && up>=22)perchedSpring(f,h,h.table+dropHeight);
 if(lake && up>=18){
  headLake(f,h,size,h.table+dropHeight,rules->catchments?uncut-h.basin.lakeFloor:0,rules->catchments);
  return;
 }
 if(mountain && rules->adaptive && !chosen){
  if(up>0){
   springPool(f,h,size,grade,rules->catchments && rules->groundwater && rules->seeps);
   if(rules->groundwater)feedSpring(f,h,size,rules->catchments,rules->joints);
   if(f.sourceZone){
    f.fractured=h.lithology!=0;
   }
  }
  return;
 }
 if(rules && up>0 && std::abs(h.across)<12 && up<22){
  f.sourceZone=true;
  if(chosen){
   f.fallKind=rules->shape?rules->shape:1+int((roll>>16)%(size.discharge>=3?4:3));
  }
 }
 if(perched && up>=22)return;
 if(f.fallKind){
  auto drop=*rules;
  if(mountain)drop.height=dropHeight;
  if(waterfall(f,h,drop,size,mountain)){
   if(perched)perchedSpring(f,h,h.table+dropHeight);
   if(lake && f.springVent){
    f.springVent=false;
    f.height=f.waterY-2;
   }
   return;
  }
 }
 const int datum=h.table+int(grade*std::clamp(up/8.,0.,1.));

 const double run=9.+std::round(2.*std::sin(h.phase));
 const double bend=2.*std::sin(h.phase)*std::sin(.22*std::clamp(up,0.,run));
 const double lateral=std::abs(h.across-bend);
 const double pool=std::hypot(lateral,(up-2.)*.85)-((rules?size.radius:3.6)+.6*std::cos(h.phase));
 const double bank=up>=0 && up<=run+2 ? std::min(pool,lateral-(rules?.8+.32*size.discharge:1.22)) : pool;
 const double distance=std::hypot(lateral,up-run);
 const double rim=std::max(0.,1.-distance/18.);
 if(f.drainageCandidate && up<=0 && bank>=0)return;
 if(bank<0){
  f.riverDistance=0;
  f.bankDistance=int(std::floor(bank));
  if(up>=0)f.waterY=datum;
  f.drainageCandidate=true;
  f.springVent=up>=run && !f.ocean;
  f.height=f.waterY+(f.springVent?3:(pool < -1.8?-3:-2));
  f.wetRock=pool>=-1.8;
 }else if(!f.drainageCandidate && rim>0){
  const double rise=std::clamp((up-run+6.)/6.,0.,1.);
  const int lip=int(std::round(rim*rim*(2.+(mountain?1.:5.)*rise+std::sin(h.phase+h.across*.7))));
  f.height=std::max(f.height,datum+lip);
  f.wetRock=(bank<(rules?size.damp:2.5) && up>0) || distance<5;
 }
}
}
int drainage::shoulderRise(const Headwater& h,const SpringRules& rules,double bank){
 const auto roll=springRoll(h);
 const int drop=supportedDrop(h,rules,roll);
 if(!drop || rules.select(roll)<0)return 0;
 const double side=std::abs(h.across),up=h.upstream;
 const double radius=std::hypot(side,up);
 const double scallop=std::sin(h.phase+.53*h.across)+.8*std::sin(.47*up-h.phase);
 const int face=smooth(int((up+side*.49+scallop+3.)*256/11));
 const int ridge=drop+4+int(std::max(0.,radius-12.)*.44+scallop);
 const int reconnect=smooth(int((96.-radius)*256/44));
 // Widen the transition near other channels, without flattening the crest.
 const int margin=smooth(int(bank*256/std::max(5.,radius*.52)));
 return ridge*(face*reconnect/256)*margin/65536;
}

int drainage::uncutHeight(unsigned seed,int x,int z){
 return upland(seed,x,z,true,true).height;
}

int drainage::rockSupport(unsigned seed,int x,int z,int table){
 const auto site=upland(seed,x,z,true,true);
 if(site.height<70 || site.highlandWeight<128 ||
    (site.lithology==0 && site.highlandWeight<200))return 0;
 return std::max(0,site.height-table-5);
}

WatershedNode watershedNode(std::uint32_t seed,std::int64_t cx,std::int64_t cz){
 const auto bx=divide(cx,8),bz=divide(cz,8);auto basin=hash(seed^0x91627u,bx,bz);
 const auto ox=bx*8+2+int(basin%4),oz=bz*8+2+int((basin>>4)%4);
 auto h=hash(seed^0x7a913u,cx,cz);WatershedNode n;
 n.cellX=cx;n.cellZ=cz;n.x=cx*256+80+int(h%97);n.z=cz*256+80+int((h>>8)%97);
 n.rank=int(std::abs(cx-ox)+std::abs(cz-oz));n.waterY=4+int((basin>>12)%5)+n.rank*2;
 n.terminal=n.rank==0;n.parentX=cx;n.parentZ=cz;
 if(!n.terminal){if(cx!=ox&&(cz==oz||(h&1)))n.parentX+=cx>ox?-1:1;else n.parentZ+=cz>oz?-1:1;}
 return n;
}
GeologyFields sampleGeologyFields(std::uint32_t seed,int x,int z,bool refined,bool modern,bool coastal,bool springs,const SpringRules* rules,bool legacyFalls){

 auto f=upland(seed,x,z,refined,modern);
 if(coastal){
  const bool mountain=rules && !legacyFalls;
  const auto route=drainage::sample(seed,x,z,springs,mountain?rules:nullptr);
  f.segmentsEvaluated=route.tested;
  f.riverDistance=int(route.center);
  f.bankDistance=int(std::floor(route.bank));
  f.ocean=route.seaDistance<0;
  f.waterY=f.ocean?0:route.water;
  f.drainageCandidate=f.ocean||route.bank<0;

  // Match the channel bed to the shelf without raising the sea floor.
  const int shelf=route.seaDistance;
  f.coastDistance=shelf;
  if(f.ocean)f.height=-1+std::max(-48,shelf/5);
  else if(shelf<180){
   const int beach=1+shelf/7;
   f.height=beach+(f.height-beach)*smooth(shelf*256/180)/256;
  }
  const int uncut=f.height;
  if(route.bank<0){
   // Overlap water across a one-block drop, even in a narrow spring.
   const int depth=std::max(2,1+std::min(6,int(-route.bank*.55)));
   f.height=std::min(f.height,f.waterY-depth);
  }else if(route.bank<96 && !f.ocean){
   // Carry the freeboard into the valley blend so the outer bank never drops off a levee.
   const int bank=f.waterY+(mountain && rules->adaptive?1+int(route.bank*.12):int(route.bank*.17));
   f.height=bank+(f.height-bank)*smooth(int(route.bank*256/96))/256;
  }
  if(route.shoulder>0 && !f.ocean)
   f.height=std::max(f.height,std::min(uncut,f.waterY+route.shoulder));
  // A dry shoulder must reach the upstream level even across a diagonal step.
  if(mountain && !rules->adaptive && route.bank>=0 && route.bank<4 && !f.ocean)
   f.height=std::max(f.height,f.waterY+1+int(route.bank*.4));
  if(mountain && !f.ocean && route.bank>=0 && route.bank<3)
   f.sealY=f.waterY-9;
  if(route.head.nearby && !f.ocean)shapeSpring(f,route.head,rules,mountain,uncut);
  if(mountain && rules->catchments && !f.ocean && !route.head.nearby &&
     route.innerBend>.045 && route.bank>=-6. && route.bank<=3. && route.center>2.){
   // Deposit only along the inside of bends. Preserve two wet layers
   // everywhere along the channel, including crossings between terraces.
   const int intensity=std::clamp(int(route.innerBend*25.),1,4);
   if(std::abs(route.bank)<1.5+intensity){
    f.bar=intensity;
    if(route.bank<0)f.height=std::min(f.waterY-2,f.height+1+intensity/3);
   }
  }
  f.height=std::clamp(f.height,-200,200);
  f.temperature=std::clamp(100+gradientNoise2D(seed^0x51c17u,x,z,1024)*100/NoiseOne-f.height/2,0,255);
  return f;
 }
 auto cx=divide(x,256),cz=divide(z,256);
 int best=INT32_MAX,basinWaterY=0;std::int64_t bestKey=INT64_MAX,bestSquared=INT64_MAX;
 constexpr int offsets[][2]={{0,0},{1,0},{-1,0},{0,1},{0,-1},{-1,-1},{1,-1},{-1,1},{1,1}};
 int innerBar=0;
 for(int k=0;k<(modern?9:5);++k){
  const auto& d=offsets[k];
  auto node=watershedNode(seed,cx+d[0],cz+d[1]);
  // Nodes in neighboring catchments never import a river across the dry divide.
  if(divide(node.cellX,8)!=divide(cx,8)||divide(node.cellZ,8)!=divide(cz,8))continue;
  if(node.terminal){auto dx=std::int64_t(x)-node.x,dz=std::int64_t(z)-node.z;f.basinDistance=int(std::sqrt(double(dx*dx+dz*dz)));basinWaterY=node.waterY;}
  ++f.segmentsEvaluated;
  auto parent=watershedNode(seed,node.parentX,node.parentZ);
  const auto vx=parent.x-node.x,vz=parent.z-node.z,len=vx*vx+vz*vz;
  const auto t=len?std::clamp<std::int64_t>(((std::int64_t(x)-node.x)*vx+(std::int64_t(z)-node.z)*vz)*65536/len,0,65536):0;
  auto dx=(std::int64_t(x)-node.x)*65536-vx*t,dz=(std::int64_t(z)-node.z)*65536-vz*t;
  int width=modern?300:256,bar=0;
  if(modern && len){
   // A quartic lateral bend vanishes with zero derivative at both shared nodes.
   const auto u=t/256;
   const auto arch=u*(256-u);
   const int bend=int(hash(seed^0x69da2u,node.cellX,node.cellZ)%41)-20;
   const auto offset=bend*arch*arch/4096;
   const auto norm=std::max(std::abs(vx),std::abs(vz));
   dx+=vz*offset/norm;
   dz-=vx*offset/norm;
   const int rank=int((node.rank*(256-u)+parent.rank*u));
   width=std::clamp(300-rank/26,224,300);
   bar=(dx*vz-dz*vx)*bend>0 && std::abs(offset)>7*65536;
  }
  const auto squared=dx*dx+dz*dz;
  // Keep the regional valley unscaled outside the channel.
  const double radial=std::sqrt(double(squared))/65536.;
  width=256+(width-256)*smooth(int((46.-radial)*8.))/256;
  const int distance=int(radial*256/width);
  const auto key=node.cellZ*16777216+node.cellX;
  if(squared<bestSquared||(squared==bestSquared&&key<bestKey)){
   innerBar=bar;best=distance;bestSquared=squared;bestKey=key;
   // Rounded endpoints agree at confluences; whole-block distance ties would pick
   // incoming segments up to a block above the outgoing river near a junction.
   f.waterY=parent.waterY+int((std::int64_t(node.waterY-parent.waterY)*(65536-t)+32768)/65536);
  }
 }
 f.riverDistance=best;
 // A broad continuous valley embeds the drainage into the same height function.
 // Outer catchment edges remain untouched because nodes and links are inset >=80 blocks.
 int valleyWidth=72;
 if(refined){
  const int localX=int(std::int64_t(x)-divide(x,2048)*2048),localZ=int(std::int64_t(z)-divide(z,2048)*2048);
  const int divideDistance=std::min({localX,2047-localX,localZ,2047-localZ});
  valleyWidth+=std::min(40,divideDistance/2);
 }
 const int valley=smooth((valleyWidth-best)*256/(valleyWidth-8));
 const int bed=f.waterY-3+std::max(0,best-5)/3;
 f.height-=std::max(0,f.height-bed)*valley/256;
 // The terminal basin shares its graph datum with every tributary endpoint.
 if(f.basinDistance<56){
  const int bowl=smooth((56-f.basinDistance)*256/28);
  const int basinBed=basinWaterY-4+std::max(0,f.basinDistance-20)/3;
  f.height-=std::max(0,f.height-basinBed)*bowl/256;
 }
 if(f.basinDistance<=28)f.waterY=basinWaterY;
 if(modern){
  const int distance=std::max(0,std::min(best,f.basinDistance-14));
  const int bank=f.waterY+1;
  if(distance<=14)f.height=f.waterY-3+(4*smooth(distance*256/14)+128)/256;
  else if(distance<46)f.height=bank+(f.height-bank)*smooth((distance-14)*256/32)/256;
  if(innerBar && distance>=6 && distance<=10)++f.height;
 }
 f.height=std::clamp(f.height,-200,200);f.drainageCandidate=best<=14||f.basinDistance<=28;
 f.temperature=std::clamp(100+gradientNoise2D(seed^0x51c17u,x,z,1024)*100/NoiseOne-f.height/2,0,255);
 return f;
}

GeologyFields sampleGeologyFields(const TerrainSettings& s,int x,int z){
 if(!hasCoast(s.profile))
  return sampleGeologyFields(s.seed,x,z,isRefinedGeology(s.profile),hasOakStands(s.profile));

 // Soil stencils, tree roots and column readers revisit the same coordinates.
 // Cache only immutable fields. Never cache player edits or clamped heights.
 struct Entry {std::uint32_t seed=0;int x=0,z=0;bool valid=false;int springs=0;GeologyFields fields;};
 thread_local std::array<Entry,32*32> cache;
 auto& slot=cache[(unsigned(x)&31u)+32*(unsigned(z)&31u)];
 const int springs=s.profile==TerrainProfile::GeologyV9?5:s.profile==TerrainProfile::GeologyV8?4:s.profile==TerrainProfile::GeologyV7?3:s.profile==TerrainProfile::GeologyV6?2:s.profile==TerrainProfile::GeologyV5?1:0;
 if(!slot.valid || slot.springs!=springs || slot.x!=x || slot.z!=z || slot.seed!=s.seed){
  slot={s.seed,x,z,true,springs,sampleGeologyFields(s.seed,x,z,true,true,true,springs!=0,springRules(springs),springs==2)};
 }
 return slot.fields;
}

int geologyWaterHeight(const GeologyFields& fields,int height){
 return fields.drainageCandidate?std::max(height,fields.waterY):height;
}
