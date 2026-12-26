// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cmath>
inline unsigned torchFlameFrame(double seconds) {
 if(!std::isfinite(seconds)||seconds<0)return 0;
 return unsigned(std::fmod(seconds,8.0/12.0)*12.0)%8;
}
