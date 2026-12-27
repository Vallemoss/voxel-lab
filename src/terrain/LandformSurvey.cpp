// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "LandformSurvey.hpp"
#include "LandscapeFields.hpp"
#include "GeologyFields.hpp"
#include "GeologySoil.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
LandformSurvey surveyLandform(const TerrainSettings& s,int x,int z){
 LandformSurvey f;
 if(!isLandscapeTerrain(s.profile)||!sampleTerrainHeight(s,x,z,f.height))return f;
 auto mode=s.profile==TerrainProfile::Meadow?BiomeMode::Plains:s.profile==TerrainProfile::Crags?BiomeMode::Highlands:BiomeMode::Natural;
 auto fields=sampleLandscapeFields(s.seed,x,z,mode);
 f.moisture=fields.moisture;f.highlandWeight=fields.highlandWeight;f.drainageCandidate=fields.river;
 if(isGeologicalTerrain(s.profile)){auto g=sampleGeologyFields(s.seed,x,z);f.moisture=g.moisture;f.highlandWeight=g.highlandWeight;f.drainageCandidate=g.drainageCandidate;}
 for(auto d:std::array<std::array<int,2>,4>{{{4,0},{-4,0},{0,4},{0,-4}}}){
  auto xx=std::clamp<std::int64_t>(std::int64_t(x)+d[0],INT32_MIN,INT32_MAX);
  auto zz=std::clamp<std::int64_t>(std::int64_t(z)+d[1],INT32_MIN,INT32_MAX);
  int h=f.height;sampleTerrainHeight(s,int(xx),int(zz),h);
  f.slope=std::max(f.slope,std::abs(h-f.height));f.curvature+=h-f.height;
 }
 f.surface=terrainLayer(s,{x,f.height,z},f.height);
 if(isGeologicalTerrain(s.profile)){f.soilDepth=sampleGeologySoil(s,x,z,f.height).depth;f.supported=true;return f;}
 if(f.surface==BlockType::Grass||f.surface==BlockType::Dirt||f.surface==BlockType::Sand){
  f.soilDepth=1;
  for(int depth=1;depth<8;++depth){auto t=terrainLayer(s,{x,f.height-depth,z},f.height);if(t!=BlockType::Dirt&&t!=BlockType::Sand)break;++f.soilDepth;}
 }
 f.supported=true;return f;
}
