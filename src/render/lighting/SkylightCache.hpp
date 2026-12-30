// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "SkySection.hpp"
#include <map>
#include <algorithm>
#include <set>

// World-anchored observed sky. 255 is unknown, 16 is occupied, 0..15 is light.
class SkylightCache {
public:
 static constexpr std::size_t PageLimit=512;
 static constexpr int IndexSide=69;
 struct Page {
  std::array<std::uint8_t,4096> cells;
  int slot=0;std::uint64_t used=0;
  Page(){cells.fill(255);}
 };
 std::map<ChunkKey,Page> pages;
 std::set<ChunkKey> dirty;
 std::uint64_t mappingRevision=0;
 explicit SkylightCache(std::size_t limit=PageLimit):capacity(std::min(limit,PageLimit)){}
 void publish(const LightVolume&);
 bool publishSection(const SkySection&);
 void invalidate(GridPosition,bool shaft=true);
 void clear(){pages.clear();dirty.clear();++mappingRevision;}
 std::optional<unsigned> sample(GridPosition)const;
private:
 std::size_t capacity;
 std::uint64_t clock=0;
};
