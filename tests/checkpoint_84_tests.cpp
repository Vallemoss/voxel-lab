// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/HorizonCache.hpp"
#include <cassert>
#include <limits>
int main(){
 HorizonCache c;TerrainSettings flat{1337,0,0};
 assert(!requestHorizon(c,flat,0,0,11));assert(!requestHorizon(c,flat,std::numeric_limits<int>::max(),0,12));
 assert(requestHorizon(c,flat,-1,-1,12));assert(c.queue.size()==625&&c.coverage==-1);
 assert(advanceHorizon(c,1)==HorizonProgress::Pending&&c.tiles.size()==1&&c.coverage==0);
 auto cursor=c.cursor;assert(requestHorizon(c,flat,-1,-1,12)&&c.cursor==cursor);
 while(advanceHorizon(c,64)==HorizonProgress::Pending){}
 assert(c.tiles.size()==625&&c.coverage==12&&horizonPayloadBytes(c)>0);
 assert(requestHorizon(c,flat,0,-1,12)&&c.tiles.size()<625);
 while(advanceHorizon(c,64)==HorizonProgress::Pending){}
 assert(c.tiles.size()==625&&c.coverage==12);
 assert(requestHorizon(c,flat,0,-1,32)&&c.queue.size()<=4225);
 assert(requestHorizon(c,flat,100,100,12)&&c.tiles.empty());
 assert(advanceHorizon(c,0)==HorizonProgress::Failed);
 auto changed=flat;changed.seed=9;assert(requestHorizon(c,changed,100,100,12)&&c.tiles.empty());
}
