// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/Terrain.hpp"
#include <array>
#include <chrono>
#include <iostream>
#include <algorithm>
int main(){
 std::cout<<"profile,seed,samples,grass,stone,sand,water_columns,min_height,max_height,cpu_ms\n";
 for(auto profile:{TerrainProfile::Natural,TerrainProfile::Meadow,TerrainProfile::Crags})for(unsigned seed:{1337u,42u,2026u}){
  auto settings=terrainPreset(profile,seed);std::size_t samples=0,grass=0,stone=0,sand=0,water=0;int low=256,high=-256;
  auto start=std::chrono::steady_clock::now();
  for(int z=-1024;z<=1024;z+=16)for(int x=-1024;x<=1024;x+=16){
   int height=0;if(!sampleTerrainHeight(settings,x,z,height))return 1;
   auto top=terrainLayer(settings,{x,height,z},height);++samples;grass+=top==BlockType::Grass;stone+=top==BlockType::Stone;sand+=top==BlockType::Sand;water+=height<0;
   low=std::min(low,height);high=std::max(high,height);
  }
  auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  std::cout<<terrainName(profile)<<','<<seed<<','<<samples<<','<<grass<<','<<stone<<','<<sand<<','<<water<<','<<low<<','<<high<<','<<elapsed<<'\n';
 }
}
