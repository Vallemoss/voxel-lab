// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "render/horizon/HorizonCache.hpp"
#include <cmath>
#include <optional>
inline constexpr int MaximumExactRadius=4;
inline constexpr std::size_t MaximumExactColumns=162;
struct VisualColumnWindow {
 int minX=0,maxX=0,minZ=0,maxZ=0;
 bool contains(HorizonKey key)const{return key[0]>=minX&&key[0]<=maxX&&key[1]>=minZ&&key[1]<=maxZ;}
 std::size_t size()const{return std::size_t(maxX-minX+1)*(maxZ-minZ+1);}
};
inline std::optional<VisualColumnWindow> visualColumnWindow(const std::array<double,3>& eye,int radius) {
 if(radius<1||radius>MaximumExactRadius)return {};
 for(double c:eye)if(!std::isfinite(c)||c<INT32_MIN+1024.0||c>INT32_MAX-1024.0)return {};
 auto x=int(std::floor((eye[0]+.5)/16)),z=int(std::floor((eye[2]+.5)/16));
 return VisualColumnWindow{x-radius,x+radius,z-radius,z+radius};
}
