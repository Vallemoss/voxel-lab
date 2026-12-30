// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/lighting/SkyColumn.hpp"
#include "LightVolume.hpp"
#include <algorithm>
#include <deque>
#include <limits>
#include <stdexcept>
namespace {
constexpr int index(int x,int y,int z){return x+LightSide*(y+LightSide*z);}
bool in(int x,int y,int z){return x>=0&&x<LightSide&&y>=0&&y<LightSide&&z>=0&&z<LightSide;}
}
LightPixel LightVolume::sample(GridPosition p) const {
 const long long x=static_cast<long long>(p.x)-minimum.x,y=static_cast<long long>(p.y)-minimum.y,z=static_cast<long long>(p.z)-minimum.z;
 if(x<0||x>=LightSide||y<0||y>=LightSide||z<0||z>=LightSide||cells.size()!=LightCellCount)return {};
 return cells[index(int(x),int(y),int(z))];
}
LightVolume buildLightVolume(GridPosition minimum,const LightRead& read,const SkyRead& sky,std::optional<GridPosition> held){
 for(int c:{minimum.x,minimum.y,minimum.z})if(c>std::numeric_limits<int>::max()-LightSide)throw std::out_of_range("Light volume origin");
 LightVolume result;result.minimum=minimum;result.cells.resize(LightCellCount);
 result.blocked.resize(LightCellCount);auto& solid=result.blocked;std::deque<int> queue;
 for(int z=0;z<LightSide;++z)for(int x=0;x<LightSide;++x){
  const int roof=sky(minimum.x+x,minimum.z+z);
  bool visible=skyExposure(roof,minimum.y+LightSide-1)==SkyExposure::Direct;
  for(int y=LightSide-1;y>=0;--y){
   GridPosition p{minimum.x+x,minimum.y+y,minimum.z+z};const int i=index(x,y,z);const auto cell=read(p);
   solid[i]=cell.status!=BlockQueryStatus::Available||isOpaqueFullCube(cell.type)||!isKnownBlock(cell.type);
   if(solid[i])visible=false;
   auto& v=result.cells[i];if(visible)v[0]=15;
   if(isTorch(cell.type))v={v[0],TorchEmission[0],TorchEmission[1],TorchEmission[2]};
   if(cell.type==BlockType::Lava)v={v[0],15,7,1};
   if(held&&samePosition(p,*held)&&!solid[i]){v[1]=TorchEmission[0];v[2]=TorchEmission[1];v[3]=TorchEmission[2];}

  }
 }
 constexpr int d[6][3]{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
 // Direct sky cells already hold their maximum. Only a lit frontier can
 // improve a neighbor; emission sources always seed all four channels.
 for(int z=0;z<LightSide;++z)for(int y=0;y<LightSide;++y)for(int x=0;x<LightSide;++x){
  const int i=index(x,y,z);const auto& value=result.cells[i];bool seed=value[1]||value[2]||value[3];
  if(value[0]&&!seed)for(const auto& delta:d){
   const int xx=x+delta[0],yy=y+delta[1],zz=z+delta[2];if(!in(xx,yy,zz))continue;
   const int j=index(xx,yy,zz);if(!solid[j]&&result.cells[j][0]+1<value[0]){seed=true;break;}
  }
  if(seed)queue.push_back(i);
 }
 while(!queue.empty()){
  const int i=queue.front();queue.pop_front();++result.propagationSteps;
  const int x=i%LightSide,y=(i/LightSide)%LightSide,z=i/(LightSide*LightSide);
  for(const auto& s:d){const int xx=x+s[0],yy=y+s[1],zz=z+s[2];if(!in(xx,yy,zz))continue;
   const int j=index(xx,yy,zz);if(solid[j])continue;bool changed=false;
   for(int c=0;c<4;++c){const int value=result.cells[i][c]-1;if(value>result.cells[j][c]){result.cells[j][c]=std::uint8_t(value);changed=true;}}
   if(changed)queue.push_back(j);
  }
 }
 return result;
}
