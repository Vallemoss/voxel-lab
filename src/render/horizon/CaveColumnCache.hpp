// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "terrain/Terrain.hpp"
#include <array>
#include <list>
#include <map>
#include <optional>

// Worker-owned generated columns only. Stored edits are overlaid after every lookup.
class CaveColumnCache {
 using Key=std::array<int,2>;
 struct Entry {std::array<BlockType,513> cells;std::list<Key>::iterator age;};
 std::optional<TerrainSettings> settings;
 std::list<Key> recent;
 std::map<Key,Entry> columns;
public:
 static constexpr std::size_t Capacity=512;
 CaveColumnCache()=default;
 CaveColumnCache(const CaveColumnCache&)=delete;
 CaveColumnCache& operator=(const CaveColumnCache&)=delete;
 std::size_t size()const{return columns.size();}
 bool sample(const TerrainSettings& s,int x,int z,std::array<BlockType,513>& out,bool& hit){
  hit=false;
  if(!settings||settings->seed!=s.seed||settings->profile!=s.profile||settings->minimumSurfaceY!=s.minimumSurfaceY||settings->maximumSurfaceY!=s.maximumSurfaceY){columns.clear();recent.clear();settings=s;}
  const Key key{x,z};auto found=columns.find(key);
  if(found!=columns.end()){recent.splice(recent.begin(),recent,found->second.age);out=found->second.cells;hit=true;return true;}
  if(!sampleTerrainRange(s,x,z,-256,out))return false;
  if(columns.size()==Capacity){columns.erase(recent.back());recent.pop_back();}
  recent.push_front(key);
  try{columns.emplace(key,Entry{out,recent.begin()});}catch(...){recent.pop_front();throw;}
  return true;
 }
};
