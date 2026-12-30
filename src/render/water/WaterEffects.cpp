// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "WaterEffects.hpp"
#include "render/SceneSpace.hpp"
#include "world/Fluid.hpp"
#include <cmath>
#include <set>
#include "world/Current.hpp"

WaterfallEffects gatherWaterfallEffects(const World& world,const std::array<double,3>& eye,int radius,const TerrainRegionSet* source){
 WaterfallEffects result;
 if(radius<1||radius>128)return result;
 for(double c:eye)if(!std::isfinite(c)||c<INT32_MIN+1024.0||c>INT32_MAX-1024.0)return result;
 const auto read=[&](int x,int y,int z){
  auto q=queryBlock(world,x,y,z);
  if(q.status==BlockQueryStatus::Available||!source)return q;
  const auto a=splitBlockPosition({x,y,z});const auto region=splitChunkPosition(a.chunk).region;const RegionKey key{region.x,region.y,region.z};
  auto it=source->inactive.find(key);if(it==source->inactive.end())return q;
  const auto* chunk=findRegionChunk(it->second,a.chunk);
  return chunk?BlockQuery{BlockQueryStatus::Available,getChunkBlock(*chunk,a.local.x,a.local.y,a.local.z)}:q;
 };
 const auto water=[&](int x,int y,int z){auto q=read(x,y,z);return q.status==BlockQueryStatus::Available&&isWater(q.type);};
 const auto air=[&](int x,int y,int z){auto q=read(x,y,z);return q.status==BlockQueryStatus::Available&&q.type==BlockType::Air;};
 std::set<RegionKey> visited;
 const auto scan=[&](const auto& regions){
  for(const auto& [key,region]:regions){
   if(!visited.insert(key).second)continue;
   if(std::abs(double(key[0])*32+15.5-eye[0])>radius+16||std::abs(double(key[1])*32+15.5-eye[1])>radius+16||std::abs(double(key[2])*32+15.5-eye[2])>radius+16)continue;
   for(int cy=0;cy<2;++cy)for(int cz=0;cz<2;++cz)for(int cx=0;cx<2;++cx){
    GridPosition chunkKey{region.position.x*2+cx,region.position.y*2+cy,region.position.z*2+cz};
    const auto* chunk=findRegionChunk(region,chunkKey);if(!chunk)continue;
    for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
     if(!isWater(getChunkBlock(*chunk,x,y,z)))continue;
     const int xx=chunkKey.x*16+x,yy=chunkKey.y*16+y,zz=chunkKey.z*16+z;
     const double dx=xx-eye[0],dy=yy-eye[1],dz=zz-eye[2];
     if(dx*dx+dy*dy+dz*dz>double(radius)*radius||!water(xx,yy+1,zz))continue;
     int contacts=0;
     for(auto d:std::array<std::array<int,2>,4>{{{{1,0}},{{-1,0}},{{0,1}},{{0,-1}}}})
      contacts+=water(xx+d[0],yy,zz+d[1])&&air(xx+d[0],yy+1,zz+d[1]);
     if(!contacts || read(xx,yy+1,zz).type!=BlockType::WaterFalling)continue;
     const auto energy=fallEnergy([&](int x,int y,int z){return read(x,y,z).type;},xx,yy,zz);
     if(energy.drop<1)continue;
     // A receiving surface and a continuous falling column define the impact.
     auto impact=worldToRenderPoint({double(xx),yy-.5+SourceWaterHeight+.02,double(zz)});
     result.impacts.push_back({float(impact[0]),float(impact[1]),float(impact[2])});
     if(energy.force()>1. && energy.depth>=2){
      // Place a secondary ring on the open pool rather than inside the curtain.
      for(auto d:std::array<std::array<int,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
       int u=xx+d[0],v=zz+d[1];
       if(!water(u,yy,v)||!air(u,yy+1,v))continue;
       auto ring=worldToRenderPoint({double(u),yy-.5+SourceWaterHeight+.025,double(v)});
       result.impacts.push_back({float(ring[0]),float(ring[1]),float(ring[2])});
       break;
      }
     }
     if(energy.force()>.65){
      // Reuse the animated foam billboard at the foot of energetic drops.
      result.spray.push_back({float(impact[0]),float(impact[1]),float(impact[2])});
      if(energy.width>=3 && energy.depth>1)
       result.spray.push_back({float(impact[0]+.18),float(impact[1]+.25),float(impact[2]-.13)});
     }
     int top=yy+1;
     while(top<world.maximumY&&top-yy<512&&water(xx,top+1,zz))++top;
     if(top-yy>3&&air(xx,top+1,zz)){
      auto crest=worldToRenderPoint({double(xx),top-.5+SourceWaterHeight,double(zz)});
      result.crests.push_back({float(crest[0]),float(crest[1]),float(crest[2])});
     }
     if(result.impacts.size()>=64){result.impacts.resize(64);return;}
    }
   }
  }
 };
 scan(world.regions);if(source&&result.impacts.size()<64)scan(source->inactive);
 return result;
}
