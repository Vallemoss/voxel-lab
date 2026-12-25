// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.


#pragma once
#include "PlayerPhysics.hpp"
#include <cmath>
// Digital axes share one speed budget; pitch never changes ground-plane speed.
inline CollisionVector horizontalMovement(double yaw,int forward,int strafe,bool sprint) {
 if(!std::isfinite(yaw)||forward<-1||forward>1||strafe<-1||strafe>1)return {};
 double length=std::hypot(forward,strafe);if(length==0)return {};
 double speed=(sprint?PlayerSprintSpeed:PlayerWalkSpeed)/length;
 return {(std::cos(yaw)*forward-std::sin(yaw)*strafe)*speed,0,
         (std::sin(yaw)*forward+std::cos(yaw)*strafe)*speed};
}
