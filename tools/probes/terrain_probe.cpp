// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/SurfaceSurvey.hpp"
#include <charconv>
#include <iostream>
#include <string_view>
#include <cstdint>
int main(int argc,char** argv) {
 if(argc!=5){std::cerr<<"Usage: terrain_probe <natural|plains-v2|highlands-v2|wilds|plains|highlands> <seed> <x> <z>\n";return 2;}
 auto number=[](std::string_view s,auto& value){auto [end,error]=std::from_chars(s.data(),s.data()+s.size(),value);return error==std::errc{}&&end==s.data()+s.size();};
 std::uint32_t seed=0;int x=0,z=0;
 if(!number(argv[2],seed)||!number(argv[3],x)||!number(argv[4],z))return 2;
 const std::string_view name=argv[1];
 const auto profile=name=="natural"?TerrainProfile::Natural:name=="plains-v2"?TerrainProfile::Meadow:name=="highlands-v2"?TerrainProfile::Crags:name=="wilds"?TerrainProfile::Wilds:name=="plains"?TerrainProfile::Plains:TerrainProfile::Highlands;
 if(name!="natural"&&name!="plains-v2"&&name!="highlands-v2"&&name!="wilds"&&name!="plains"&&name!="highlands")return 2;
 const auto result=inspectSurface(terrainPreset(profile,seed),x,z);
 if(!result.supported)return 1;
 std::cout<<"profile,seed,x,z,biome,height,highland_weight,slope,temperature,moisture,feature\n"
 <<name<<','<<seed<<','<<x<<','<<z<<','<<surfaceBiomeName(result.fields.biome)<<','<<result.height<<','
 <<result.fields.highlandWeight<<','<<result.slope<<','<<result.fields.temperature<<','<<result.fields.moisture<<','<<surfaceFeatureName(result.feature)<<'\n';
}
