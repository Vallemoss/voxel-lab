// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.


#pragma once
#include "PlayerPhysics.hpp"
#include <cmath>
#include <algorithm>
// Digital axes share one speed budget; pitch never changes ground-plane speed.
inline CollisionVector horizontalMovement(double yaw,int forward,int strafe,bool sprint) {
 if(!std::isfinite(yaw)||forward<-1||forward>1||strafe<-1||strafe>1)return {};
 double length=std::hypot(forward,strafe);if(length==0)return {};
 double speed=(sprint?PlayerSprintSpeed:PlayerWalkSpeed)/length;
 return {(std::cos(yaw)*forward-std::sin(yaw)*strafe)*speed,0,
         (std::sin(yaw)*forward+std::cos(yaw)*strafe)*speed};
}

// Fresh edges only; capture/focus loss discards an unfinished gesture.
struct FlightTapState { double sincePress = 1.0; };
inline bool flightDoubleTap(FlightTapState& tap,bool pressed,double seconds,bool active=true) {
 if(!active||!std::isfinite(seconds)||seconds<0){tap={};return false;}
 tap.sincePress=std::min(1.0,tap.sincePress+seconds);
 if(!pressed)return false;
 const bool toggle=tap.sincePress<=0.28;
 tap.sincePress=toggle?1.0:0.0;
 return toggle;
}
inline CollisionVector flightMovement(double yaw,int forward,int strafe,int vertical) {
 if(!std::isfinite(yaw)||forward<-1||forward>1||strafe<-1||strafe>1||vertical<-1||vertical>1)return {};
 auto v=horizontalMovement(yaw,forward,strafe,false);v[1]=vertical*PlayerWalkSpeed;
 const double length=std::hypot(v[0],v[1],v[2]);
 if(length)for(auto& c:v)c=c/length*PlayerFlightSpeed;
 return v;
}
