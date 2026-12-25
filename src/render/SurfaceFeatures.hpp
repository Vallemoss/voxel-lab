// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/TerrainRegions.hpp"
#include "HorizonMesh.hpp"
#include "TerrainVisual.hpp"
#include <array>
enum class VegetationQuality { Off, Flat, Volumetric };
inline constexpr std::array<unsigned,6> PlantLayers{16,17,18,19,20,21};
struct PlantInstance {float x,y,z;bool operator==(const PlantInstance&) const=default;};
struct PlantPlacement {unsigned kind;int height;PlantInstance instance;};
struct PlantPlacementCache {
 std::optional<TerrainSettings> settings;
 std::map<std::array<int,2>,std::optional<PlantPlacement>> cells;
 std::size_t hits=0,misses=0;
};
void invalidatePlantPlacement(PlantPlacementCache&,GridPosition);
struct PlantGeometry {std::vector<HorizonVertex> vertices;std::vector<std::uint32_t> indices;};
PlantGeometry buildPlantGeometry(const std::vector<unsigned char>& lowLayers,unsigned kind,bool volumetric);
std::array<std::vector<PlantInstance>,5> gatherSurfacePlants(const TerrainRegionSet&,const std::array<double,3>& eye,int radius=24,TerrainVisualCache* cache=nullptr,PlantPlacementCache* placements=nullptr);
