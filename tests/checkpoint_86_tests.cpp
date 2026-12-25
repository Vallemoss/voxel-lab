// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/HorizonFog.hpp"
#include <cassert>
int main(){
 assert(horizonFogLimit(12,12,0,0,30)==160);
 assert(horizonFogLimit(32,32,0,0,30)==480);
 assert(horizonFogLimit(12,0,0,0,30)==28);
 assert(horizonFogLimit(12,-1,0,0,0.1)==0.25f);
 const float next=approachHorizonFog(30,160,0.016);
 assert(next>30&&next<160);
 assert(approachHorizonFog(160,20,0.016)==20);
 assert(approachHorizonFog(30,160,0)==30);
 for(int radius:{12,20,32})for(int coverage=0;coverage<=radius;++coverage)
 for(double x:{-0.49,0.0,7.0,15.49}){auto end=horizonFogLimit(radius,coverage,x,x,20);assert(end>0&&end<=(radius-2)*16);}
}
