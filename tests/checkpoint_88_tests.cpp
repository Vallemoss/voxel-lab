// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/HorizonCache.hpp"
#include <cassert>
#include <limits>
int main(){
 HorizonCache c;TerrainSettings flat{1337,0,0};
 assert(requestHorizon(c,flat,-10,5,32));assert(c.queue.size()==4225);
 assert(advanceHorizon(c,4,-1)==HorizonProgress::Failed);
 assert(advanceHorizon(c,4,std::numeric_limits<double>::quiet_NaN())==HorizonProgress::Failed);
 int steps=0;
 while(c.cursor<c.queue.size()){auto before=c.serial;assert(advanceHorizon(c,64,2)!=HorizonProgress::Failed);assert(c.serial>before&&c.serial-before<=64);assert(c.tiles.size()<=4225);assert(++steps<5000);}
 assert(c.coverage==32&&c.tiles.size()==4225);
 for(int x:{-9,-8,-20,-10}){assert(requestHorizon(c,flat,x,5,12));for(int i=0;i<3;++i)assert(advanceHorizon(c,4)!=HorizonProgress::Failed);assert(c.tiles.size()<=625);}
}
