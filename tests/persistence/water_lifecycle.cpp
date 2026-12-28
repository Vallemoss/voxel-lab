// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "world/WaterSimulation.hpp"
#include <cassert>
namespace {int run(){
 TerrainRegionSet source(TerrainSettings{1337,0,0});
 for(int x=0;x<2;++x)assert(activateTerrainRegion(source,{x,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(source.active,31,1,16,BlockType::Water));WaterSimulation simulation;simulation.sourceConversion=false;simulation.notify({31,1,16});
 for(int i=0;i<60;++i)simulation.advance(source.active,.25,4096);
 assert(getBlock(source.active,32,1,16)==BlockType::WaterFlow1&&getBlock(source.active,38,1,16)==BlockType::WaterFlow7);
 WorldSave save;assert(captureWorldSave(source,save));const auto bytes=encodeWorldSave(save);WorldSave decoded;assert(decodeWorldSave(bytes,decoded));
 auto restored=restoreWorldSave(decoded);assert(restored);WorldSave again;assert(captureWorldSave(*restored,again)&&encodeWorldSave(again)==bytes);
 restored->active.changes.chunks.clear();
 assert(deactivateTerrainRegion(*restored,{-1,0,-1})==TerrainRegionStatus::Deactivated);
 auto status=activateTerrainRegion(*restored,{1,0,0});assert(status==TerrainRegionStatus::AlreadyActive||status==TerrainRegionStatus::Restored);
 assert(getBlock(restored->active,32,1,16)==BlockType::WaterFlow1);
 assert(deactivateTerrainRegion(*restored,{1,0,0})==TerrainRegionStatus::Deactivated);
 assert(activateTerrainRegion(*restored,{1,0,0})==TerrainRegionStatus::Restored&&getBlock(restored->active,38,1,16)==BlockType::WaterFlow7);
 return 0;
}const bool registered=test_harness::add("simulated_water_crosses_regions_and_survives_save_and_stream_lifecycle",run);}
