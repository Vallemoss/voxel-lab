// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "World.hpp"
#include "Fluid.hpp"
#include <queue>
#include <deque>
#include <map>
#include <vector>
struct WaterChange {GridPosition position;BlockType before,after;};
struct WaterStep {std::vector<WaterChange> changes;std::size_t processed=0,queued=0;bool saturated=false;};
class WaterSimulation {
 struct Event {std::uint64_t tick;ChunkKey key;bool operator>(const Event& b)const{return tick!=b.tick?tick>b.tick:key>b.key;}};
 std::priority_queue<Event,std::vector<Event>,std::greater<Event>> events;
 std::map<ChunkKey,std::uint64_t> pending;
 std::map<RegionKey,std::deque<ChunkKey>> sleeping;
 std::size_t sleepingCells=0;
 std::map<RegionKey,const Region*> observed;
 std::deque<ChunkKey> seedChunks;
 std::uint64_t tick=0;double accumulator=0;
 bool saturated=false;
 void schedule(GridPosition);
public:
 static constexpr std::size_t QueueLimit=32768;
 std::size_t deferred()const{return sleepingCells;}
 bool sourceConversion=true;
 void notify(GridPosition);
 void observe(const World&,std::size_t chunkBudget=1);
 WaterStep advance(World&,double seconds,std::size_t cellBudget=64);
 std::size_t queued()const{return pending.size();}
 void reset(){*this=WaterSimulation{};}
};
