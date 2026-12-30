// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_TERRAIN_HPP
#define VOXEL_LAB_TERRAIN_HPP

#include "world/Block.hpp"
#include "world/Coordinates.hpp"
#include <cstdint>
#include <span>

// Version the sampling rule separately from future world/save formats.
inline constexpr std::uint32_t TerrainAlgorithmVersion=1;
inline constexpr int TerrainLatticeSpacing=16;
inline constexpr int TerrainMaximumSurfaceY=31;

enum class TerrainProfile : std::uint32_t { Classic = 1, Uplands = 2, Strata = 3, Hollows = 4, FrontierLegacy = 5, Frontier = 6, Reaches = 7, Wilds = 8, Plains = 9, Highlands = 10, Natural = 11, Meadow = 12, Crags = 13, Geology = 14, GeologyV2 = 15, GeologyV3 = 16, GeologyV4 = 17, GeologyV5 = 18, GeologyV6 = 19, GeologyV7 = 20, GeologyV8 = 21, GeologyV9 = 22 };

inline constexpr bool hasCoast(TerrainProfile p){return p==TerrainProfile::GeologyV4||p==TerrainProfile::GeologyV5||p==TerrainProfile::GeologyV6||p==TerrainProfile::GeologyV7||p==TerrainProfile::GeologyV8||p==TerrainProfile::GeologyV9;}
inline constexpr bool hasOakStands(TerrainProfile p){return p==TerrainProfile::GeologyV3||hasCoast(p);}
inline constexpr bool isRefinedGeology(TerrainProfile p){return p==TerrainProfile::GeologyV2||hasOakStands(p);}
inline constexpr bool isGeologicalTerrain(TerrainProfile p){return p==TerrainProfile::Geology||isRefinedGeology(p);}
inline constexpr bool isLandscapeTerrain(TerrainProfile p){return isGeologicalTerrain(p)||p==TerrainProfile::Natural||p==TerrainProfile::Meadow||p==TerrainProfile::Crags;}
inline constexpr bool isBiomeTerrain(TerrainProfile p) {
 return isLandscapeTerrain(p) || p==TerrainProfile::Wilds || p==TerrainProfile::Plains || p==TerrainProfile::Highlands;
}
inline constexpr bool hasSignedTerrain(TerrainProfile p) {
 return p==TerrainProfile::Reaches || isBiomeTerrain(p);
}

struct TerrainSettings {
    std::uint32_t seed=1337;
    int minimumSurfaceY=8;
    int maximumSurfaceY=20;
    TerrainProfile profile = TerrainProfile::Classic;
};

TerrainSettings terrainPreset(TerrainProfile profile, std::uint32_t seed);
const char* terrainName(TerrainProfile profile);
// Lower Y region of the initial two-region vertical window.
int terrainOriginLowerRegion(const TerrainSettings& settings);
bool validTerrainSettings(const TerrainSettings& settings);
// Upper envelope before carving. Query the stored world for actual ground or edits.
bool sampleTerrainHeight(const TerrainSettings& settings,int x,int z,int& height);
// Classify a cell using the already sampled column height.
BlockType terrainLayer(const TerrainSettings& settings, const GridPosition& position, int height);
// Predict the generator's type; this does not query stored/edited World data.
bool sampleTerrainBlock(const TerrainSettings& settings,const GridPosition& position,BlockType& type);

bool sampleTerrainRange(const TerrainSettings&,int x,int z,int firstY,std::span<BlockType> output);

#endif
