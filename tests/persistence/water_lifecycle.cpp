// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include "world/WaterSimulation.hpp"
#include <cassert>
namespace {
void replaySpring(int sign){
    const auto settings=terrainPreset(TerrainProfile::GeologyV9,1337);
    TerrainRegionSet source(settings);
    const int origin=sign>0?31:-32;
    const GridPosition upstream{sign>0?0:-1,7,0}, downstream{sign>0?1:-2,7,0};
    for(auto region:{upstream,downstream})
        assert(activateTerrainRegion(source,region)==TerrainRegionStatus::Generated);
    // Isolate the solver from procedural water with a capped, elevated flume.
    auto x=[&](int i){return origin+i*sign;};
    for(int i=-1;i<=8;++i){
        assert(setBlock(source.active,x(i),240,16,BlockType::Stone));
        for(int z:{15,17})assert(setBlock(source.active,x(i),241,z,BlockType::Stone));
    }
    for(int i:{-1,8})assert(setBlock(source.active,x(i),241,16,BlockType::Stone));
    assert(setBlock(source.active,x(0),241,16,BlockType::Water));
    WaterSimulation water;
    water.notify({origin,241,16});
    for(int tick=0;tick<32;++tick)assert(!water.advance(source.active,.25).saturated);
    assert(getBlock(source.active,x(7),241,16)==BlockType::WaterFlow7);
    source.active.changes.chunks.clear();
    assert(deactivateTerrainRegion(source,downstream)==TerrainRegionStatus::Deactivated);
    assert(setBlock(source.active,origin,241,16,BlockType::Air));
    WorldSave save,decoded;
    assert(captureWorldSave(source,save)&&decodeWorldSave(encodeWorldSave(save),decoded));
    auto world=restoreWorldSave(decoded);
    assert(world && world->settings.profile==TerrainProfile::GeologyV9);
    world->active.changes.chunks.clear();
    for(auto region:{upstream,downstream}){
        assert(deactivateTerrainRegion(*world,{region.x==upstream.x?-1:0,
               terrainOriginLowerRegion(settings),-1})==TerrainRegionStatus::Deactivated);
        assert(activateTerrainRegion(*world,region)==TerrainRegionStatus::Restored);
    }
    WaterSimulation resumed;
    for(int tick=0;tick<80;++tick){
        resumed.observe(world->active,8);
        assert(!resumed.advance(world->active,.25,4096).saturated);
    }
    for(int i=0;i<=7;++i)assert(getBlock(world->active,x(i),241,16)==BlockType::Air);
    WorldSave finalState;
    assert(captureWorldSave(*world,finalState));
    for(const auto& edit:finalState.edits)assert(!isWater(edit.type));
}

int run(){
 replaySpring(-1);
 replaySpring(1);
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
