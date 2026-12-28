// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/GeologyFields.hpp"
#include "terrain/GeologySoil.hpp"
#include <array>
#include <iostream>
#include <string_view>
struct Histogram {unsigned samples=0,grass=0,rock=0;std::array<unsigned,10> depth{};};
int main(int argc,char** argv){
 const bool refined=argc==2&&std::string_view(argv[1])=="geology-v2";if(argc>2||(argc==2&&!refined))return 2;
 std::cout<<"seed,blend_band,samples,grass,stone,depth0,depth1,depth2,depth3,depth4,depth5,depth6,depth7,depth8,depth9\n";
 for(auto seed:{1337u,42u,2026u}){
  auto settings=terrainPreset(refined?TerrainProfile::GeologyV2:TerrainProfile::Geology,seed);std::array<Histogram,3> bins;
  for(int z=-4096;z<=4096;z+=43)for(int x=-4096;x<=4096;x+=47){auto f=sampleGeologyFields(settings,x,z);auto soil=sampleGeologySoil(settings,x,z,f.height);auto& b=bins[f.highlandWeight<64?0:f.highlandWeight<192?1:2];++b.samples;b.grass+=soil.surface==BlockType::Grass;b.rock+=soil.surface==BlockType::Stone;++b.depth[soil.depth];}
  for(int band=0;band<3;++band){auto b=bins[band];std::cout<<seed<<','<<band<<','<<b.samples<<','<<b.grass<<','<<b.rock;for(auto n:b.depth)std::cout<<','<<n;std::cout<<'\n';}
 }
}
