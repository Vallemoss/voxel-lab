// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cmath>
#include <cstddef>
struct LiveWorkBudget {std::size_t nativeSlices=8,horizonJobs=2;};
// Admission guidance, not a hard frame deadline. Always permit progress.
inline LiveWorkBudget liveWorkBudget(double elapsedMilliseconds,bool foregroundBusy){
 if(!std::isfinite(elapsedMilliseconds)||elapsedMilliseconds<0||foregroundBusy||elapsedMilliseconds>=4)return {2,1};
 return {8,2};
}
