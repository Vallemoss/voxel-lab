// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#pragma once
#include <algorithm>
#include <cmath>
inline constexpr int HotbarLogicalWidth=332,HotbarLogicalHeight=52;
struct HotbarArea {int x=0,y=0,width=0,height=0;float scale=0;};
struct HotbarLabelArea {int x=0,y=0,width=0,height=0;};
inline HotbarArea hotbarArea(int width,int height,int reservedRight=0){
 const int usable=width-std::clamp(reservedRight,0,std::max(0,width));
 if(usable<352||height<88)return {};
 const int barWidth=std::min(int(std::lround(usable*.4)),int(std::floor((height-64)*1328./208.)));
 const int barHeight=int(std::lround(barWidth*208./1328.));
 return {(usable-barWidth)/2,8,barWidth,barHeight,barWidth/332.f};
}
inline HotbarLabelArea hotbarLabelArea(const HotbarArea& bar,unsigned selected,int width,int reservedRight=0){
 if(!bar.scale||selected>=9)return {};
 const float unit=std::max(.5625f,bar.width/1328.f);
 const int w=int(std::lround(384*unit)),h=int(std::lround(80*unit));
 const float center=bar.x+(166+124*selected)*(bar.width/1328.f);
 const int usable=width-std::clamp(reservedRight,0,std::max(0,width));
 return {std::clamp(int(std::lround(center-w*.5f)),0,std::max(0,usable-w)),bar.y+bar.height,w,h};
}
