// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/LandformSurvey.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <algorithm>
// Deterministic RGB diagnostic overlays: elevation, slope, and moisture; CSV retains all fields.
int main(int argc,char** argv){
 if(argc!=2){std::cerr<<"usage: landform_survey OUTPUT_DIRECTORY\n";return 2;}
 std::filesystem::create_directories(argv[1]);
 for(auto p:{TerrainProfile::Natural,TerrainProfile::Meadow,TerrainProfile::Crags,TerrainProfile::Geology,TerrainProfile::GeologyV2})for(auto seed:{1337u,42u,2026u})for(int step:{4,16}){
  auto stem=std::filesystem::path(argv[1])/(std::string(terrainName(p))+"_"+std::to_string(seed)+"_"+std::to_string(step));
  std::ofstream csv(stem.string()+".csv"),ppm(stem.string()+".ppm",std::ios::binary);
  csv<<"x,z,height,slope,curvature,moisture,soil_depth,surface,highland_weight,drainage_candidate\n";
  constexpr int n=65;ppm<<"P6\n"<<n<<" "<<n<<"\n255\n";
  auto settings=terrainPreset(p,seed);
  for(int z=-32;z<=32;++z)for(int x=-32;x<=32;++x){auto f=surveyLandform(settings,x*step,z*step);if(!f.supported)return 1;
   csv<<x*step<<','<<z*step<<','<<f.height<<','<<f.slope<<','<<f.curvature<<','<<f.moisture<<','<<f.soilDepth<<','<<int(f.surface)<<','<<f.highlandWeight<<','<<f.drainageCandidate<<'\n';
   unsigned char rgb[]{static_cast<unsigned char>(std::clamp(f.height+64,0,255)),static_cast<unsigned char>(std::min(255,f.slope*16)),static_cast<unsigned char>(f.moisture)};ppm.write(reinterpret_cast<char*>(rgb),3);
  }
  if(!csv||!ppm)return 1;
 }
}
