// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/Terrain.hpp"
#include "render/geometry/Bounds.hpp"
#include <vector>
#include <cstdint>
struct TerrainRegionSet;
class CaveColumnCache;
struct HorizonColumn {int height=0;BlockType type=BlockType::Air;int soilDepth=4;};
struct HorizonVertex {float x,y,z,u,v;std::uint32_t flags;};
static_assert(sizeof(HorizonVertex)==24);
struct HorizonMesh {
 bool ready=false,volumetric=false,exactVoxels=false;
 int chunkX=0,chunkZ=0,step=1;
 Bounds3 bounds;
 std::vector<HorizonVertex> vertices;
 std::vector<std::uint32_t> indices;
 std::size_t columnsSampled=0,generatedColumnCacheHits=0;
};
bool sampleHorizonColumn(const TerrainSettings&,int x,int z,HorizonColumn&,const TerrainRegionSet* source=nullptr);
HorizonMesh buildHorizonMesh(const TerrainSettings&,int chunkX,int chunkZ,int step,const TerrainRegionSet* source=nullptr);

HorizonMesh buildCaveHorizonMesh(const TerrainSettings&,int chunkX,int chunkZ,const TerrainRegionSet* source=nullptr,CaveColumnCache* cache=nullptr);

struct ColumnTimings { double sampleMs=0,overlayMs=0,meshMs=0; };
HorizonMesh buildExactColumnMesh(const TerrainSettings&,int chunkX,int chunkZ,const TerrainRegionSet* source=nullptr,CaveColumnCache* cache=nullptr,ColumnTimings* times=nullptr);
// A 16 x 513 x 16 voxel column with a one-cell halo on every face, X fastest, then Z and Y.
HorizonMesh meshExactCells(HorizonMesh metadata,const std::vector<BlockType>& cells);
