// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/ViewDistance.hpp"
#include <algorithm>
#include <array>
#include <cmath>
// Shrinking coverage hides missing terrain immediately. Expansion approaches the safe limit.
inline float horizonFogLimit(int radius,int coverage,double localX,double localZ,double detailedDistance) {
 if(!validViewDistance(radius)||!std::isfinite(localX)||!std::isfinite(localZ)||!std::isfinite(detailedDistance))return 0.25f;
 const double edge=std::min({localX+0.5,15.5-localX,localZ+0.5,15.5-localZ});
 const double distant=coverage<0?0.0:coverage*16.0+edge;
 return float(std::max(0.25,std::min(double((radius-2)*16),std::max(detailedDistance,distant)-2)));
}
inline float approachHorizonFog(float current,float limit,double seconds) {
 if(!std::isfinite(limit)||limit<=0)return 0.25f;
 if(!std::isfinite(current)||current<=0||current>limit)return limit;
 if(!std::isfinite(seconds)||seconds<0)return current;
 return current+(limit-current)*float(1-std::exp(-3*std::min(seconds,0.1)));
}
