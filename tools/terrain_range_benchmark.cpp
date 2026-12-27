// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/TerrainChunk.hpp"
#include <array>
#include <chrono>
#include <cassert>
#include <iostream>
#include <cstdint>
int main(){
 std::cout<<"profile,method,round,milliseconds,checksum\n";
 for(auto profile:{TerrainProfile::Reaches,TerrainProfile::Natural,TerrainProfile::Geology}){
  auto settings=terrainPreset(profile,1337);std::uint64_t expected=0;
  for(int round=-2;round<9;++round)for(int order=0;order<2;++order){
   bool prepared=bool((round+2+order)%2);auto start=std::chrono::steady_clock::now();std::uint64_t checksum=1469598103934665603ull;
   for(int z=-4;z<=16;z+=4)for(int x=-4;x<=16;x+=4){
    std::array<BlockType,513> values{};
    if(prepared){assert(sampleTerrainRange(settings,x,z,-256,values));}
    else for(int y=-256;y<=256;y+=16){TerrainColumn part;assert(sampleTerrainColumn(settings,{x,y,z},part));for(int j=0;j<16&&y+j<=256;++j)values[y+j+256]=part[j];}
    for(auto type:values){checksum^=static_cast<unsigned>(type);checksum*=1099511628211ull;}
   }
   double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
   if(!expected)expected=checksum;
   assert(checksum==expected);
   if(round>=0)std::cout<<terrainName(profile)<<','<<(prepared?"prepared":"slices")<<','<<round<<','<<elapsed<<','<<checksum<<'\n';
  }
 }
}
