// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "SurfaceSurvey.hpp"
#include "LandscapeFields.hpp"
#include "GeologyFields.hpp"
#include <array>
#include <limits>
#include <algorithm>
#include <cstdlib>
SurfaceSurvey inspectSurface(const TerrainSettings& settings,int x,int z) {
 SurfaceSurvey result;GeologyFields geology;
 if(!isBiomeTerrain(settings.profile)||!sampleTerrainHeight(settings,x,z,result.height))return result;
 result.waterHeight=result.height;
 const auto mode=settings.profile==TerrainProfile::Plains?BiomeMode::Plains:
     settings.profile==TerrainProfile::Highlands?BiomeMode::Highlands:BiomeMode::Natural;
 result.fields=sampleBiomeFields(settings.seed,x,z,mode);
 if(isGeologicalTerrain(settings.profile)){
  geology=sampleGeologyFields(settings,x,z);const auto& f=geology;result.waterHeight=geologyWaterHeight(f,result.height);result.fields.height=f.height;result.fields.highlandWeight=f.highlandWeight;result.fields.moisture=f.moisture;result.fields.temperature=f.temperature;result.fields.biome=f.highlandWeight>=128?SurfaceBiome::Highlands:SurfaceBiome::Plains;result.fields.outcropHeight=0;result.fields.drySwale=false;
 }else if(isLandscapeTerrain(settings.profile)){
  const auto mode2=settings.profile==TerrainProfile::Meadow?BiomeMode::Plains:settings.profile==TerrainProfile::Crags?BiomeMode::Highlands:BiomeMode::Natural;
  const auto f=sampleLandscapeFields(settings.seed,x,z,mode2);
  result.fields.height=f.height;result.fields.highlandWeight=f.highlandWeight;result.fields.moisture=f.moisture;result.fields.temperature=f.temperature;
  result.fields.biome=f.highlandWeight>=128?SurfaceBiome::Highlands:SurfaceBiome::Plains;result.fields.outcropHeight=0;result.fields.drySwale=f.river;
 }
 result.surface=terrainLayer(settings,{x,result.height,z},result.height);
 for(auto delta:std::array<std::array<int,2>,4>{{{{4,0}},{{-4,0}},{{0,4}},{{0,-4}}}}) {
  const auto xx=std::int64_t(x)+delta[0],zz=std::int64_t(z)+delta[1];
  if(xx<std::numeric_limits<int>::min()||xx>std::numeric_limits<int>::max()||
     zz<std::numeric_limits<int>::min()||zz>std::numeric_limits<int>::max())continue;
  int height=result.height;
  if(sampleTerrainHeight(settings,int(xx),int(zz),height))result.slope=std::max(result.slope,std::abs(height-result.height));
 }
 result.feature=result.surface==BlockType::Air?SurfaceFeature::CaveEntrance:
     result.fields.outcropHeight>0?SurfaceFeature::RockOutcrop:
     result.surface==BlockType::Stone?SurfaceFeature::RockySlope:
     result.fields.drySwale?SurfaceFeature::DrySwale:
     result.slope>=3?SurfaceFeature::Hillside:SurfaceFeature::Grassland;
 if(isGeologicalTerrain(settings.profile)&&result.waterHeight>result.height)result.feature=geology.ocean?SurfaceFeature::Ocean:geology.basinDistance<=28?SurfaceFeature::TerminalBasin:SurfaceFeature::RiverChannel;
 result.supported=true;return result;
}
const char* surfaceFeatureName(SurfaceFeature feature) {
 switch(feature) {
 case SurfaceFeature::Grassland:return "grassland";
 case SurfaceFeature::Hillside:return "hillside";
 case SurfaceFeature::DrySwale:return "dry-swale";
 case SurfaceFeature::RockOutcrop:return "rock-outcrop";
 case SurfaceFeature::RockySlope:return "rocky-slope";
 case SurfaceFeature::CaveEntrance:return "cave-entrance";
 case SurfaceFeature::RiverChannel:return "river-channel";
 case SurfaceFeature::Ocean:return "ocean";
 case SurfaceFeature::TerminalBasin:return "terminal-basin";
 }
 return "invalid";
}
