// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <algorithm>
#include <cmath>
inline constexpr float FeatureViewDistance=96,FeatureFadeStart=80,FeatureModelStart=24,FeatureModelEnd=32;
inline constexpr int FeaturePreloadRadius=104;
inline float featureModelWeight(float distance){
 float t=std::clamp((distance-FeatureModelStart)/(FeatureModelEnd-FeatureModelStart),0.f,1.f);return 1-t*t*(3-2*t);
}
inline float featureViewWeight(float distance){
 float t=std::clamp((distance-FeatureFadeStart)/(FeatureViewDistance-FeatureFadeStart),0.f,1.f);return 1-t*t*(3-2*t);
}
