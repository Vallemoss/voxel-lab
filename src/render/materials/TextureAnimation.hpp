// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <array>
#include <cmath>
#include <algorithm>
enum class AnimatedTexture {WaterSurface,LavaSurface,WaterFlow,LavaFlow,Foam,Ripple};
inline constexpr std::array<std::array<int,8>,6> AnimationLayers{{
 {{14,27,28,29,30,31,32,33}},{{15,34,35,36,37,38,39,40}},
 {{23,41,42,43,44,45,46,47}},{{24,48,49,50,51,52,53,54}},
 {{25,55,56,57,58,59,60,61}},{{26,62,63,64,65,66,67,68}}
}};
inline constexpr std::array<int,6> AnimationFps{{4,2,8,4,12,8}};
inline int textureAnimationLayer(AnimatedTexture kind,double seconds) {
 const auto i=static_cast<unsigned>(kind);if(i>=AnimationLayers.size())return 0;
 if(!std::isfinite(seconds)||seconds<0)return AnimationLayers[i][0];
 const double cycle=8.0/AnimationFps[i];
 const auto frame=std::min(7,int(std::fmod(seconds,cycle)*AnimationFps[i]));
 return AnimationLayers[i][frame];
}
