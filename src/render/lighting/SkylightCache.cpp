// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "SkylightCache.hpp"
#include <algorithm>
#include <cstdlib>

void SkylightCache::publish(const LightVolume& field){
 if(!capacity||field.cells.size()!=LightCellCount||field.blocked.size()!=LightCellCount)return;
 // Exclude the incomplete four-cell field fringe. Repeated observations retain
 // the strongest known path until an opacity edit explicitly invalidates it.
 const auto first=splitBlockPosition({field.minimum.x+4,field.minimum.y+4,field.minimum.z+4}).chunk;
 const auto last=splitBlockPosition({field.minimum.x+28,field.minimum.y+28,field.minimum.z+28}).chunk;
 const auto stamp=++clock;
 for(int cz=first.z;cz<=last.z;++cz)for(int cy=first.y;cy<=last.y;++cy)for(int cx=first.x;cx<=last.x;++cx){
  const ChunkKey key{cx,cy,cz};
  if(!pages.contains(key)){
   int slot=0;
   if(pages.size()==capacity){
    auto oldest=std::min_element(pages.begin(),pages.end(),[](const auto& a,const auto& b){return a.second.used<b.second.used;});
    slot=oldest->second.slot;dirty.erase(oldest->first);pages.erase(oldest);
   }else{
    std::set<int> used;for(const auto& [k,p]:pages){(void)k;used.insert(p.slot);}
    while(used.contains(slot))++slot;
   }
   pages[key].slot=slot;++mappingRevision;
  }
  auto& page=pages.at(key);page.used=stamp;bool changed=false;
  for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x){
   const int xx=cx*16+x-field.minimum.x,yy=cy*16+y-field.minimum.y,zz=cz*16+z-field.minimum.z;
   if(xx<4||xx>28||yy<4||yy>28||zz<4||zz>28)continue;
   const auto i=xx+33*(yy+33*zz);auto& old=page.cells[x+16*(y+16*z)];
   const unsigned value=field.blocked[i]?16:field.cells[i][0];
   const unsigned merged=value==16?16:old<16?std::max<unsigned>(old,value):value;
   if(old!=merged){old=std::uint8_t(merged);changed=true;}
  }
  if(changed)dirty.insert(key);
 }
}
bool SkylightCache::publishSection(const SkySection& result){
 auto it=pages.find(result.key);
 if(it==pages.end()||(result.levels.size()!=1&&result.levels.size()!=4096))return false;
 auto& page=it->second;
 if(result.levels.size()==1)page.cells.fill(result.levels.front());
 else std::copy(result.levels.begin(),result.levels.end(),page.cells.begin());
 page.used=++clock;
 dirty.insert(result.key);
 return true;
}
void SkylightCache::invalidate(GridPosition p,bool shaft){
 for(auto& [key,page]:pages){
  if(std::abs(static_cast<long long>(key[0])*16+7-p.x)>23||std::abs(static_cast<long long>(key[2])*16+7-p.z)>23||static_cast<long long>(key[1])*16>static_cast<long long>(p.y)+15)continue;
  bool changed=false;
  for(int z=0;z<16;++z)for(int x=0;x<16;++x){
   const auto horizontal=std::abs(static_cast<long long>(key[0])*16+x-p.x)+std::abs(static_cast<long long>(key[2])*16+z-p.z);
   if(horizontal>14)continue;
   for(int y=0;y<16;++y)if(const auto dy=static_cast<long long>(key[1])*16+y-p.y;horizontal+(shaft?std::max(0LL,dy):std::abs(dy))<=14){auto& cell=page.cells[x+16*(y+16*z)];if(cell!=255){cell=255;changed=true;}}
  }
  if(changed)dirty.insert(key);
 }
}
std::optional<unsigned> SkylightCache::sample(GridPosition p)const{
 const auto a=splitBlockPosition(p);auto found=pages.find({a.chunk.x,a.chunk.y,a.chunk.z});
 if(found==pages.end())return {};
 const auto value=found->second.cells[a.local.x+16*(a.local.y+16*a.local.z)];
 return value==255?std::nullopt:std::optional<unsigned>{value};
}
