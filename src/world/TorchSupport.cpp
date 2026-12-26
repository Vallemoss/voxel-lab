// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TorchSupport.hpp"
#include "Torch.hpp"
#include <climits>
std::size_t removeUnsupportedTorches(World& world,GridPosition changed){
 std::size_t removed=0;
 constexpr GridPosition offsets[]={{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
 for(auto d:offsets){
  const long long x=static_cast<long long>(changed.x)+d.x,y=static_cast<long long>(changed.y)+d.y,z=static_cast<long long>(changed.z)+d.z;
  if(x<INT_MIN||x>INT_MAX||y<INT_MIN||y>INT_MAX||z<INT_MIN||z>INT_MAX)continue;
  GridPosition p{int(x),int(y),int(z)};auto q=queryBlock(world,p.x,p.y,p.z);if(!isTorch(q.type))continue;
  auto s=torchSupport(q.type);
  const long long sx=x+s.x,sy=y+s.y,sz=z+s.z;
  if(sx<INT_MIN||sx>INT_MAX||sy<INT_MIN||sy>INT_MAX||sz<INT_MIN||sz>INT_MAX)continue;
  const auto support=queryBlock(world,int(sx),int(sy),int(sz));
  if(support.status==BlockQueryStatus::Available&&!isOpaqueFullCube(support.type))
   if(setBlock(world,p.x,p.y,p.z,BlockType::Air))++removed;
 }
 return removed;
}
