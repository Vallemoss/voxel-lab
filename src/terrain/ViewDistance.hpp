// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Chunk.hpp"
#include <optional>
#include <string_view>
#include <charconv>
#include <cmath>
inline constexpr int MinimumViewChunks=12, MaximumViewChunks=32, DefaultViewChunks=12;
inline constexpr int WorldMinimumY=-256, WorldMaximumY=256, SeaLevelY=0;
inline bool validViewDistance(int chunks){return chunks>=MinimumViewChunks && chunks<=MaximumViewChunks;}
inline std::optional<int> parseViewDistance(std::string_view value) {
 int chunks=0;auto result=std::from_chars(value.data(),value.data()+value.size(),chunks);
 if(result.ec!=std::errc{} || result.ptr!=value.data()+value.size() || !validViewDistance(chunks))return {};
 return chunks;
}
inline bool insideVerticalDomain(int y){return y>=WorldMinimumY && y<=WorldMaximumY;}
inline int viewRadiusBlocks(int chunks){return validViewDistance(chunks)?chunks*ChunkSize:0;}
