// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "WaterEffects.hpp"
#include "SceneSpace.hpp"
#include <cmath>
std::vector<PlantInstance> gatherWaterImpacts(const World& world,const std::array<double,3>& eye,int radius){
 std::vector<PlantInstance> result;
 if(radius<1||radius>32)return result;
 for(double c:eye)if(!std::isfinite(c)||c<INT32_MIN+64.0||c>INT32_MAX-64.0)return result;
 const auto water=[&](int x,int y,int z){auto q=queryBlock(world,x,y,z);return q.status==BlockQueryStatus::Available&&q.type==BlockType::Water;};
 const auto air=[&](int x,int y,int z){auto q=queryBlock(world,x,y,z);return q.status==BlockQueryStatus::Available&&q.type==BlockType::Air;};
 for(const auto& [key,region]:world.regions){
  (void)key;
  for(int cy=0;cy<2;++cy)for(int cz=0;cz<2;++cz)for(int cx=0;cx<2;++cx){
   GridPosition chunkKey{region.position.x*2+cx,region.position.y*2+cy,region.position.z*2+cz};
   if(std::abs(chunkKey.x*16+7.5-eye[0])>radius+8||std::abs(chunkKey.y*16+7.5-eye[1])>radius+8||std::abs(chunkKey.z*16+7.5-eye[2])>radius+8)continue;
   const auto* chunk=findRegionChunk(region,chunkKey);if(!chunk)continue;
   for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
    if(getChunkBlock(*chunk,x,y,z)!=BlockType::Water)continue;
    const int xx=chunkKey.x*16+x,yy=chunkKey.y*16+y,zz=chunkKey.z*16+z;
    const double dx=xx-eye[0],dy=yy-eye[1],dz=zz-eye[2];
    if(dx*dx+dy*dy+dz*dz>radius*radius||!water(xx,yy+1,zz))continue;
    int contacts=0;
    for(auto d:std::array<std::array<int,2>,4>{{{{1,0}},{{-1,0}},{{0,1}},{{0,-1}}}})
     contacts+=water(xx+d[0],yy,zz+d[1])&&air(xx+d[0],yy+1,zz+d[1]);
    if(contacts<2)continue;
    auto p=worldToRenderPoint({double(xx),yy+.52,double(zz)});
    result.push_back({float(p[0]),float(p[1]),float(p[2])});if(result.size()==64)return result;
   }
  }
 }
 return result;
}
