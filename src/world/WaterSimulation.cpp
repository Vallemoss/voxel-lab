// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "WaterSimulation.hpp"
#include <algorithm>
#include <cmath>
#include <array>
#include <climits>
namespace {
constexpr std::array<GridPosition,6> Neighbors{{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
constexpr std::array<GridPosition,4> Sides{{{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}}};
GridPosition add(GridPosition a,GridPosition b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
bool bounded(GridPosition p){return p.x>INT_MIN+8&&p.x<INT_MAX-8&&p.y>INT_MIN+8&&p.y<INT_MAX-8&&p.z>INT_MIN+8&&p.z<INT_MAX-8;}
BlockQuery read(const World& world,GridPosition p){return queryBlock(world,p.x,p.y,p.z);}
bool replaceable(BlockQuery q){return q.status==BlockQueryStatus::Available&&(q.type==BlockType::Air||isWater(q.type)||isTorch(q.type));}
bool descent(const World& world,GridPosition p){auto below=read(world,add(p,{0,-1,0}));return replaceable(below)&&below.type!=BlockType::Water;}
std::array<bool,4> outlets(const World& world,GridPosition source){
 std::array<int,4> distance;distance.fill(999);std::array<bool,4> possible{};
 if(descent(world,source))return possible;
 for(int side=0;side<4;++side){
  auto start=add(source,Sides[side]);if(!replaceable(read(world,start)))continue;possible[side]=true;
  // Three side steps reach at most 1+4+8+12 distinct positions.
  constexpr int radius=3, stride=2*radius+1;
  constexpr int capacity=1+2*radius*(radius+1);
  struct Node { GridPosition cell; int depth; };
  std::array<Node,capacity> frontier;
  std::array<bool,stride*stride> seen{};
  auto index=[&](GridPosition p){
   return (p.x-start.x+radius)+stride*(p.z-start.z+radius);
  };
  seen[index(source)]=seen[index(start)]=true;
  frontier[0]={start,0};
  int tail=1;
  for(int head=0;head<tail;++head){
   const auto [point,depth]=frontier[head];
   if(descent(world,point)){distance[side]=depth;break;}
   if(depth==radius)continue;
   for(auto d:Sides){
    auto next=add(point,d);
    auto& visited=seen[index(next)];
    if(visited)continue;
    visited=true;
    if(replaceable(read(world,next)))frontier[tail++]={next,depth+1};
   }
  }
 }
 const int closest=*std::min_element(distance.begin(),distance.end());
 for(int i=0;i<4;++i)possible[i]=possible[i]&&(closest==999||distance[i]==closest);
 return possible;
}
}
void WaterSimulation::schedule(GridPosition p){
 if(!bounded(p))return;
 const ChunkKey key{p.x,p.y,p.z};if(pending.contains(key))return;
 if(pending.size()==QueueLimit){saturated=true;return;}
 pending.emplace(key,tick+1);events.push({tick+1,key});
}
void WaterSimulation::notify(GridPosition p){if(!bounded(p))return;schedule(p);for(auto d:Neighbors)schedule(add(p,d));}
void WaterSimulation::observe(const World& world,std::size_t budget){
 for(auto it=observed.begin();it!=observed.end();)if(!world.regions.contains(it->first))it=observed.erase(it);else ++it;
 for(const auto& [key,region]:world.regions){auto found=observed.find(key);if(found!=observed.end()&&found->second==&region)continue;observed[key]=&region;
  for(int y=0;y<2;++y)for(int z=0;z<2;++z)for(int x=0;x<2;++x)seedChunks.push_back({key[0]*2+x,key[1]*2+y,key[2]*2+z});
 }
 for(std::size_t done=0;done<budget&&!seedChunks.empty();++done){const auto key=seedChunks.front();seedChunks.pop_front();
  const auto region=splitChunkPosition({key[0],key[1],key[2]}).region;const auto* stored=findRegion(world,region);if(!stored)continue;const auto* chunk=findRegionChunk(*stored,{key[0],key[1],key[2]});if(!chunk)continue;
  for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){const auto type=getChunkBlock(*chunk,x,y,z);GridPosition p{key[0]*16+x,key[1]*16+y,key[2]*16+z};
   if(isWater(type)){for(auto d:Neighbors){auto q=read(world,add(p,d));if(q.status==BlockQueryStatus::Available&&(q.type==BlockType::Air||isTorch(q.type))){notify(p);break;}}}
   else if(type==BlockType::Air&&(x==0||x==15||z==0||z==15||y==0||y==15))for(auto d:Neighbors)if(isWater(read(world,add(p,d)).type))notify(add(p,d));
  }
 }
}
WaterStep WaterSimulation::advance(World& world,double seconds,std::size_t budget){
 WaterStep result;if(!std::isfinite(seconds)||seconds<0||budget>4096){result.queued=pending.size();return result;}
 accumulator+=std::min(seconds,.5);while(accumulator+1e-12>=WaterTickSeconds){accumulator-=WaterTickSeconds;++tick;}
 // Visit resident keys only. A distant frontier must not starve local edits.
 std::size_t wakeBudget=std::min<std::size_t>(budget,64);
 for(const auto& entry:world.regions){
  auto it=sleeping.find(entry.first);
  if(it==sleeping.end())continue;
  auto& cells=it->second;
  while(wakeBudget && !cells.empty() && pending.size()<QueueLimit){
   const auto k=cells.front();
   schedule({k[0],k[1],k[2]});
   cells.pop_front();
   --wakeBudget;
   --sleepingCells;
  }
  if(cells.empty())sleeping.erase(it);
 }
 std::map<ChunkKey,std::array<bool,4>> paths;
 const auto chosen=[&](GridPosition from,GridPosition to){const ChunkKey key{from.x,from.y,from.z};auto it=paths.find(key);if(it==paths.end())it=paths.emplace(key,outlets(world,from)).first;
  for(int i=0;i<4;++i)if(samePosition(add(from,Sides[i]),to))return it->second[i];
  return false;
 };
 while(result.processed<budget&&!events.empty()&&events.top().tick<=tick){const auto event=events.top();events.pop();pending.erase(event.key);++result.processed;const GridPosition p{event.key[0],event.key[1],event.key[2]};
  const auto current=read(world,p);
  if(current.status==BlockQueryStatus::RegionMissing){
   if(sleepingCells<QueueLimit){
    auto r=splitChunkPosition(splitBlockPosition(p).chunk).region;
    sleeping[{r.x,r.y,r.z}].push_back(event.key);
    ++sleepingCells;
   }else saturated=true;
   continue;
  }
  if(!replaceable(current))continue;
  auto desired=current.type;
  if(current.type!=BlockType::Water){
   const auto above=read(world,add(p,{0,1,0}));
   if(isWater(above.type))desired=BlockType::WaterFalling;
   else{unsigned strength=0,sources=0,submergedSources=0;
    const auto below=read(world,add(p,{0,-1,0}));
    // An adjacent pool one cell lower already receives a channel's flow.
    // Do not create a second sheet across the pool or renew it into a source.
    const bool pool=below.status==BlockQueryStatus::Available && below.type==BlockType::Water;
    for(auto d:Sides){const auto neighbor=add(p,d);const auto q=read(world,neighbor);
     if(pool && isWater(q.type) && isWater(read(world,add(neighbor,{0,-1,0})).type)){
      submergedSources+=q.type==BlockType::Water;
      continue;
     }
     if(q.type==BlockType::Water)++sources;
     if(isWater(q.type)&&chosen(neighbor,p))strength=std::max(strength,waterStrength(q.type));
    }
    // A hole surrounded by a single continuous pool can still refill.
    if(sourceConversion && pool && submergedSources+sources==4)desired=BlockType::Water;
    else if(sourceConversion&&sources>=2&&below.status==BlockQueryStatus::Available&&(isOpaqueFullCube(below.type)||below.type==BlockType::Water))desired=BlockType::Water;
    else desired=strength>1?flowingWater(9-strength):BlockType::Air;
   }
  }
  // Unrelated dry Air never washes away a torch until water actually reaches it.
  if(isTorch(current.type)&&desired==BlockType::Air)continue;
  if(desired!=current.type){if(!setBlock(world,p.x,p.y,p.z,desired))continue;result.changes.push_back({p,current.type,desired});notify(p);paths.clear();}
  if(!isWater(desired))continue;
  const auto down=add(p,{0,-1,0});const auto below=read(world,down);
  if(replaceable(below)&&below.type!=BlockType::Water){if(below.type!=BlockType::WaterFalling)schedule(down);continue;}
  if(waterStrength(desired)<=1)continue;
  auto path=paths.find(event.key);
  if(path==paths.end())path=paths.emplace(event.key,outlets(world,p)).first;
  const auto& directions=path->second;
  for(int i=0;i<4;++i)if(directions[i]){const auto next=add(p,Sides[i]);const auto q=read(world,next);if(q.status==BlockQueryStatus::Available&&!isWater(q.type))schedule(next);}
 }
 result.queued=pending.size();result.saturated=saturated;return result;
}
