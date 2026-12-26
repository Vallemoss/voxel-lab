// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cmath>
#include <algorithm>
inline unsigned torchFlameFrame(double seconds) {
 if(!std::isfinite(seconds)||seconds<0)return 0;
 // Tolerate sub-nanosecond accumulation error exactly at an authored frame boundary.
 return unsigned(std::floor(std::fmod(seconds,8.0/12.0)*12.0+1e-9))%8;
}

// Unwrapped active visual time: a render stall advances at most one quarter second.
inline double advanceEffectClock(double seconds,double frameSeconds){
 if(!std::isfinite(seconds)||seconds<0)seconds=0;
 if(!std::isfinite(frameSeconds)||frameSeconds<=0)return seconds;
 return seconds+std::min(frameSeconds,.25);
}
