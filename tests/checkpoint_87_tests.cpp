// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/HorizonCache.hpp"
#include "terrain/TerrainRegions.hpp"
#include "diagnostics/StatsPanel.hpp"
#include <cassert>
int main(){
 assert(nextViewDistance(12)==16&&nextViewDistance(32)==12&&nextViewDistance(12,true)==32&&nextViewDistance(32,true)==28);
 TerrainSettings s{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet regions(s);
 assert(activateTerrainRegion(regions,{0,0,0})==TerrainRegionStatus::Generated);
 assert(setBlock(regions.active,2,5,2,BlockType::Stone));
 HorizonColumn c;assert(sampleHorizonColumn(s,2,2,c,&regions)&&c.height==5&&c.type==BlockType::Stone);
 regions.active.changes.chunks.clear();
 assert(deactivateTerrainRegion(regions,{0,0,0})==TerrainRegionStatus::Deactivated);
 assert(sampleHorizonColumn(s,2,2,c,&regions)&&c.height==5);
 HorizonCache cache;cache.source=&regions;assert(requestHorizon(cache,s,0,0,12));
 assert(advanceHorizon(cache,1)==HorizonProgress::Pending);
 auto serial=cache.tiles.at({0,0}).serial;invalidateHorizon(cache,{2,5,2});
 assert(requestHorizon(cache,s,0,0,12));assert(advanceHorizon(cache,1)==HorizonProgress::Pending);
 assert(cache.tiles.at({0,0}).serial>serial);
 FrameStatistics stats{60,1,0.02,{}};auto before=makeStatsPanel(stats,{});
 stats.lastFrame.viewDistanceChunks=32;stats.lastFrame.horizonCoverageChunks=30;stats.lastFrame.horizonPending=12;
 assert(makeStatsPanel(stats,{}).pixels!=before.pixels);
}
