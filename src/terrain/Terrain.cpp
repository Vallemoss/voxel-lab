// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Ore.hpp"
#include "Oak.hpp"
#include "TerrainChunk.hpp"
#ifdef VOXEL_STUDIO_RECIPES
#include "terrain/recipe/Study.hpp"
#endif

#include "Climate.hpp"
#include "LandscapeFields.hpp"
#include "GeologyFields.hpp"
#include "GeologySoil.hpp"
#include "NoiseFields.hpp"
#include "BiomeFields.hpp"
#include "ViewDistance.hpp"
#include <cstdint>
#include <algorithm>
#include <array>
#include <limits>

namespace {
struct LatticeAxis {
    std::int64_t cell;
    std::int64_t local;
};

// Floor division keeps the local coordinate nonnegative on both sides of zero.
LatticeAxis splitAxis(int coordinate, int spacing = TerrainLatticeSpacing) {
    const auto wide=static_cast<std::int64_t>(coordinate);
    LatticeAxis result{wide/spacing,wide%spacing};
    if (result.local<0) {--result.cell;result.local+=spacing;}
    return result;
}

// Fixed unsigned arithmetic maps seed and lattice coordinates to a corner value.
std::uint32_t cornerValue(std::uint32_t seed,std::int64_t x,std::int64_t z) {
    std::uint32_t value=seed
        ^ (static_cast<std::uint32_t>(x)*0x9e3779b9u)
        ^ (static_cast<std::uint32_t>(z)*0x85ebca6bu);
    value^=value>>16;value*=0x7feb352du;
    value^=value>>15;value*=0x846ca68bu;
    value^=value>>16;
    return value>>24; // 0..255, with no floating-point distribution.
}

// Cubic interpolation weight: t*t*(3-2*t), scaled by spacing cubed.
std::int64_t smoothWeight(std::int64_t local) {
    return local*local*(3*TerrainLatticeSpacing-2*local);
}
// A fixed-point octave has the same 0..255 range at every lattice spacing.
int octave(std::uint32_t seed, int x, int z, int spacing) {
    const auto u = splitAxis(x, spacing), v = splitAxis(z, spacing);
    const auto scale = std::int64_t(spacing)*spacing*spacing;
    const auto weight = [spacing](std::int64_t p) { return p*p*(3*spacing - 2*p); };
    const auto wx = weight(u.local), wz = weight(v.local);
    const auto row = [&](std::int64_t j) {
        return cornerValue(seed,u.cell,j)*(scale-wx) + cornerValue(seed,u.cell+1,j)*wx;
    };
    return static_cast<int>((row(v.cell)*(scale-wz) + row(v.cell+1)*wz)/(scale*scale));
}

// Each Y plane samples its own X/Z lattice. Keep the rounding order fixed.
constexpr int CaveStep = 7;
int cavePlane(std::uint32_t seed, int x, int z, int plane) {
    return octave(seed ^ 0x13a4f67bu ^ (std::uint32_t(plane)*0x27d4eb2du), x, z, 12);
}

bool caveOpening(int lower, int upper, int local) {
    constexpr int scale = CaveStep*CaveStep*CaveStep;
    const int w = local*local*(3*CaveStep-2*local);
    return lower*(scale-w) + upper*w > 158*scale;
}

// Preserve three basal cells and a small column of support near the spawn point.
bool protectedColumn(int x, int z) {
    return x >= -3 && x <= 3 && z >= -3 && z <= 3;
}

bool carved(std::uint32_t seed, const GridPosition& p) {
    if (p.y < 3 || protectedColumn(p.x,p.z)) return false;
    const int plane = p.y / CaveStep;
    return caveOpening(cavePlane(seed,p.x,p.z,plane), cavePlane(seed,p.x,p.z,plane+1),
                       p.y % CaveStep);
}

int relief(std::uint32_t seed, int x, int z) {
    struct Layer { int spacing, weight; std::uint32_t salt; };
    constexpr std::array<Layer,4> layers{{
        {64,6,0xb715u}, {32,4,0xf5a1u}, {16,2,0x35bdu}, {8,1,0xa4c3u}
    }};
    int sum = 0, weights = 0;
    for (auto layer : layers) {
        int n = octave(seed ^ layer.salt, x, z, layer.spacing);
        // Fold the middle octave around its midpoint to form long crests.
        if (layer.spacing == 32) n = 2*std::min(n,255-n);
        sum += n*layer.weight;
        weights += layer.weight;
    }
    return sum/weights;
}
} // namespace

TerrainSettings terrainPreset(TerrainProfile profile, std::uint32_t seed) {
    if (isLandscapeTerrain(profile)) return {seed,-200,200,profile};
    if (hasSignedTerrain(profile)) return {seed,-64,160,profile};
    if (profile == TerrainProfile::Classic) return {seed,8,20,profile};
    return {seed,4,30,profile};
}

int terrainOriginLowerRegion(const TerrainSettings& settings) {
    if(!hasSignedTerrain(settings.profile))return 0;
    int height=0;if(!sampleTerrainHeight(settings,0,0,height))return 0;
    return int(splitAxis(height+16,32).cell)-1;
}

const char* terrainName(TerrainProfile profile) {
    switch (profile) {
        case TerrainProfile::Classic: return "classic";
        case TerrainProfile::Uplands: return "uplands";
        case TerrainProfile::Strata: return "strata";
        case TerrainProfile::Hollows: return "hollows";
        case TerrainProfile::FrontierLegacy: return "frontier-legacy";
        case TerrainProfile::Frontier: return "frontier";
        case TerrainProfile::Reaches: return "reaches";
        case TerrainProfile::Wilds: return "wilds";
        case TerrainProfile::Plains: return "plains";
        case TerrainProfile::Highlands: return "highlands";
        case TerrainProfile::Natural:return "natural";
        case TerrainProfile::Meadow:return "plains-v2";
        case TerrainProfile::Crags:return "highlands-v2";
        case TerrainProfile::Geology:return "geology";
        case TerrainProfile::GeologyV9:return "geology-v9";
        case TerrainProfile::GeologyV8:return "geology-v8";
        case TerrainProfile::GeologyV7:return "geology-v7";
        case TerrainProfile::GeologyV6:return "geology-v6";
        case TerrainProfile::GeologyV5:return "geology-v5";
        case TerrainProfile::GeologyV4:return "geology-v4";
        case TerrainProfile::GeologyV3:return "geology-v3";
        case TerrainProfile::GeologyV2:return "geology-v2";
    }
    return "invalid";
}

bool validTerrainSettings(const TerrainSettings& settings) {
    if(hasSignedTerrain(settings.profile))return settings.minimumSurfaceY>=WorldMinimumY+3 && settings.maximumSurfaceY<=WorldMaximumY-3 && settings.minimumSurfaceY<=settings.maximumSurfaceY;
    return (settings.profile == TerrainProfile::Classic || settings.profile == TerrainProfile::Uplands
            || settings.profile == TerrainProfile::Strata || settings.profile == TerrainProfile::Hollows || settings.profile == TerrainProfile::FrontierLegacy || settings.profile == TerrainProfile::Frontier)
        && settings.minimumSurfaceY>=0
        && settings.maximumSurfaceY>=settings.minimumSurfaceY
        && settings.maximumSurfaceY<=TerrainMaximumSurfaceY;
}

namespace {
BiomeMode biomeMode(TerrainProfile profile) {
 return (profile==TerrainProfile::Plains||profile==TerrainProfile::Meadow)?BiomeMode::Plains:(profile==TerrainProfile::Highlands||profile==TerrainProfile::Crags)?BiomeMode::Highlands:BiomeMode::Natural;
}
}
bool sampleTerrainHeight(const TerrainSettings& settings,int x,int z,int& height) {
#ifdef VOXEL_STUDIO_RECIPES
    if(auto s=studio::study(settings)){height=s->sample(x,z).height;return true;}
#endif

    if (!validTerrainSettings(settings)) return false;
    if (settings.minimumSurfaceY==settings.maximumSurfaceY) {
        height=settings.minimumSurfaceY;return true;
    }
    if(isGeologicalTerrain(settings.profile)) {height=std::clamp(sampleGeologyFields(settings,x,z).height,settings.minimumSurfaceY,settings.maximumSurfaceY);return true;}
    if(isLandscapeTerrain(settings.profile)) {
        height=std::clamp(sampleLandscapeFields(settings.seed,x,z,biomeMode(settings.profile)).height,settings.minimumSurfaceY,settings.maximumSurfaceY);return true;
    }
    if(isBiomeTerrain(settings.profile)) {
        height=std::clamp(sampleBiomeFields(settings.seed,x,z,biomeMode(settings.profile)).height,
                          settings.minimumSurfaceY,settings.maximumSurfaceY);
        return true;
    }
    if(hasSignedTerrain(settings.profile)) {
        const int continental=(3*octave(settings.seed^0x67235u,x,z,512)+octave(settings.seed^0x97c51u,x,z,256))/4;
        const int span=settings.maximumSurfaceY-settings.minimumSurfaceY;
        height=std::clamp(settings.minimumSurfaceY+continental*span/255+(relief(settings.seed,x,z)-128)/5,
                          settings.minimumSurfaceY,settings.maximumSurfaceY);
        return true;
    }
    if (settings.profile != TerrainProfile::Classic) {
        const int span = settings.maximumSurfaceY - settings.minimumSurfaceY;
        height = settings.minimumSurfaceY + (relief(settings.seed,x,z)*span + 127)/255;
        if(settings.profile==TerrainProfile::FrontierLegacy || settings.profile==TerrainProfile::Frontier) {
            const auto c=sampleClimate(settings.seed,x,z);
            const int adjustment=c.biome==Biome::Highlands?3:c.biome==Biome::Drylands?-2:0;
            height=std::clamp(height+adjustment,settings.minimumSurfaceY,settings.maximumSurfaceY);
        }
        return true;
    }
    const auto axisX=splitAxis(x),axisZ=splitAxis(z);
    constexpr std::int64_t scale=TerrainLatticeSpacing*TerrainLatticeSpacing*TerrainLatticeSpacing;
    const auto weightX=smoothWeight(axisX.local),weightZ=smoothWeight(axisZ.local);
    const auto lowX=scale-weightX,lowZ=scale-weightZ;
    const auto n00=static_cast<std::int64_t>(cornerValue(settings.seed,axisX.cell,axisZ.cell));
    const auto n10=static_cast<std::int64_t>(cornerValue(settings.seed,axisX.cell+1,axisZ.cell));
    const auto n01=static_cast<std::int64_t>(cornerValue(settings.seed,axisX.cell,axisZ.cell+1));
    const auto n11=static_cast<std::int64_t>(cornerValue(settings.seed,axisX.cell+1,axisZ.cell+1));
    const std::int64_t weighted=n00*lowX*lowZ+n10*weightX*lowZ+n01*lowX*weightZ+n11*weightX*weightZ;
    const auto amplitude=static_cast<std::int64_t>(settings.maximumSurfaceY-settings.minimumSurfaceY);
    // Normalize once; integer arithmetic fixes the rounding rule for this version.
    height=settings.minimumSurfaceY+static_cast<int>(weighted*amplitude/(255*scale*scale));
    return true;
}

namespace {
BlockType groundSurface(const TerrainSettings& s,int x,int z,int height) {
    if(isGeologicalTerrain(s.profile))return sampleGeologySoil(s,x,z,height).surface;
    if(isLandscapeTerrain(s.profile)) {
        if(height<=1)return BlockType::Sand;
        const auto fields=sampleLandscapeFields(s.seed,x,z,biomeMode(s.profile));
        int slope=0;
        for(auto d:std::array<std::array<int,2>,4>{{{{4,0}},{{-4,0}},{{0,4}},{{0,-4}}}}) {
            auto xx=std::int64_t(x)+d[0],zz=std::int64_t(z)+d[1];
            if(xx<INT32_MIN||xx>INT32_MAX||zz<INT32_MIN||zz>INT32_MAX)continue;
            int other=height;sampleTerrainHeight(s,int(xx),int(zz),other);slope=std::max(slope,height-other);
        }
        // Broad coherent exposure: foothills retain soil, peaks and steep walls expose rock.
        const int exposure=std::clamp((height-54)*4+std::max(0,slope-3)*24,0,220)*fields.highlandWeight/256;
        const int patch=gradientNoise2D(s.seed^0x59113u,x,z,24)*256/NoiseOne;
        return exposure>patch?BlockType::Stone:BlockType::Grass;
    }

    if(isBiomeTerrain(s.profile)) {
        const auto fields=sampleBiomeFields(s.seed,x,z,biomeMode(s.profile));
        if(fields.outcropHeight>0)return BlockType::Stone;
        if(fields.highlandWeight<=160 || height<=24)return BlockType::Grass;
        for(const auto& delta:std::array<std::array<int,2>,4>{{{{4,0}},{{-4,0}},{{0,4}},{{0,-4}}}}) {
            const auto xx=std::int64_t(x)+delta[0],zz=std::int64_t(z)+delta[1];
            if(xx<std::numeric_limits<int>::min() || xx>std::numeric_limits<int>::max()
              || zz<std::numeric_limits<int>::min() || zz>std::numeric_limits<int>::max())continue;
            int other=height;
            if(sampleTerrainHeight(s,int(xx),int(zz),other) && height-other>=3)return BlockType::Stone;
        }
        return BlockType::Grass;
    }
    if(s.profile!=TerrainProfile::Frontier)return BlockType::Grass;
    const auto mask=(std::uint32_t(x)*0x9e3779b9u ^ std::uint32_t(z)*0x85ebca6bu ^ s.seed)&7u;
    if(mask>=2 || height<s.minimumSurfaceY+6)return sampleClimate(s.seed,x,z).biome==Biome::Drylands?BlockType::Dirt:BlockType::Grass;
    int relief=0,other=0;
    for(auto delta:std::array<std::array<int,2>,4>{{{{4,0}},{{-4,0}},{{0,4}},{{0,-4}}}}) {
        const auto xx=std::int64_t(x)+delta[0],zz=std::int64_t(z)+delta[1];
        if(xx<std::numeric_limits<int>::min() || xx>std::numeric_limits<int>::max()
          || zz<std::numeric_limits<int>::min() || zz>std::numeric_limits<int>::max())continue;
        if(sampleTerrainHeight(s,int(xx),int(zz),other))relief=std::max(relief,height-other);
    }

    if(relief>=3)return BlockType::Stone;
    return sampleClimate(s.seed,x,z).biome==Biome::Drylands?BlockType::Dirt:BlockType::Grass;
}
BlockType materialAtDepth(const TerrainSettings& settings, int y, int height) {
    if(settings.profile==TerrainProfile::Frontier) {
        if(y==height)return BlockType::Grass;
        return y<=std::min(12,height-4)?BlockType::Stone:BlockType::Dirt;
    }
    if (y == height) return BlockType::Grass;
    if ((settings.profile == TerrainProfile::Strata || settings.profile == TerrainProfile::Hollows || settings.profile == TerrainProfile::FrontierLegacy || settings.profile == TerrainProfile::Frontier)
        && y < height - 2) return BlockType::Stone;
    return BlockType::Dirt;
}
}

// Evaluate one candidate per plot and reject roots on steep or submerged soil.
static OakColumn woodland(const TerrainSettings& settings,int x,int z){
    if(!hasOakStands(settings.profile))return {};
    return sampleOak(settings.seed,x,z,[&](int rx,int rz,unsigned roll,int& root){
        if(roll>=55 || protectedColumn(rx,rz))return false;
        const auto field=sampleGeologyFields(settings,rx,rz);
        const int density=std::clamp((field.moisture-36)/2-field.highlandWeight/14,0,55);
        if(int(roll)>=density || !sampleTerrainHeight(settings,rx,rz,root))return false;
        const auto soil=sampleGeologySoil(settings,rx,rz,root);
        return soil.surface==BlockType::Grass && soil.slope<=5;
    });
}

bool sampleTerrainColumn(const TerrainSettings& settings, GridPosition base, TerrainColumn& column) {
    if(hasOakStands(settings.profile))
        return sampleTerrainRange(settings,base.x,base.z,base.y,column);
#ifdef VOXEL_STUDIO_RECIPES
    if(studio::study(settings))return sampleTerrainRange(settings,base.x,base.z,base.y,column);
#endif

    int height = 0;
    if (!sampleTerrainHeight(settings,base.x,base.z,height)) return false;
    column.fill(BlockType::Air);
    if(hasSignedTerrain(settings.profile)) {
        const bool natural=isLandscapeTerrain(settings.profile);
        const auto soil=isGeologicalTerrain(settings.profile)?sampleGeologySoil(settings,base.x,base.z,height):GeologySoil{};
        const int waterHeight=isGeologicalTerrain(settings.profile)?soil.waterHeight:natural?std::max(height,SeaLevelY):height;
        const auto lastWide=std::min<std::int64_t>({waterHeight,WorldMaximumY,std::int64_t(base.y)+ChunkSize-1});
        const int first=std::max(base.y,WorldMinimumY);
        if(first>lastWide)return true;
        const int last=int(lastWide);
        const auto top=isGeologicalTerrain(settings.profile)?soil.surface:isBiomeTerrain(settings.profile)?groundSurface(settings,base.x,base.z,height):
            sampleClimate(settings.seed,base.x,base.z).biome==Biome::Drylands?BlockType::Dirt:BlockType::Grass;
        for(int y=first;y<=last;++y)column[y-base.y]=isGeologicalTerrain(settings.profile)&&y<=height?embeddedOre(geologySoilLayer(soil,y,height),settings.seed,base.x,y,base.z,height):y>height?BlockType::Water:y==height?top:y<=height-4||(natural&&top==BlockType::Stone)?BlockType::Stone:natural&&top==BlockType::Sand?BlockType::Sand:BlockType::Dirt;
        int y=std::max(first,WorldMinimumY+3);
        const bool surfaceEntry=!natural && isBiomeTerrain(settings.profile) &&
            sampleBiomeFields(settings.seed,base.x,base.z,biomeMode(settings.profile)).entranceCandidate;
        const int caveLast=isBiomeTerrain(settings.profile) && !surfaceEntry?std::min(last,height-6):last;
        if(y>caveLast || protectedColumn(base.x,base.z))return true;
        int plane=int(splitAxis(y,CaveStep).cell);
        int lower=cavePlane(settings.seed,base.x,base.z,plane);
        while(y<=caveLast){
            const int upper=cavePlane(settings.seed,base.x,base.z,plane+1);
            const int end=std::min(caveLast,(plane+1)*CaveStep-1);
            for(;y<=end;++y)if(caveOpening(lower,upper,y-plane*CaveStep))column[y-base.y]=natural&&y<=-232&&gradientNoise2D(settings.seed^0x7137u,base.x,base.z,32)>38000?BlockType::Lava:BlockType::Air;
            lower=upper;++plane;
        }
        return true;
    }
    if (base.y > height || base.y < 1 - ChunkSize) return true;
    const int first = std::max(0,base.y);
    const int last = std::min(height,base.y + ChunkSize - 1);
    for (int y = first; y <= last; ++y)
        column[y-base.y] = materialAtDepth(settings,y,height);
    if(settings.profile==TerrainProfile::FrontierLegacy && height>=base.y && height<=last){
        auto biome=sampleClimate(settings.seed,base.x,base.z).biome;
        column[height-base.y]=biome==Biome::Highlands?BlockType::Stone:biome==Biome::Drylands?BlockType::Dirt:BlockType::Grass;
    }

    if(settings.profile==TerrainProfile::Frontier && height>=base.y && height<=last)
        column[height-base.y]=groundSurface(settings,base.x,base.z,height);
    const int start = std::max(3,first);
    if ((settings.profile != TerrainProfile::Hollows && settings.profile != TerrainProfile::FrontierLegacy && settings.profile != TerrainProfile::Frontier) || start > last || protectedColumn(base.x,base.z))
        return true;
    int plane = start / CaveStep;
    int lower = cavePlane(settings.seed,base.x,base.z,plane);
    for (int y = start; y <= last; ++plane) {
        const int upper = cavePlane(settings.seed,base.x,base.z,plane+1);
        const int limit = std::min(last,(plane+1)*CaveStep - 1);
        for (; y <= limit; ++y) {
            if (caveOpening(lower,upper,y - plane*CaveStep)) column[y-base.y] = BlockType::Air;
        }
        lower = upper;
    }
    return true;
}

BlockType terrainLayer(const TerrainSettings& settings, const GridPosition& position, int height) {
#ifdef VOXEL_STUDIO_RECIPES
    if(auto s=studio::study(settings))return s->block(position.x,position.y,position.z);
#endif

    if(hasSignedTerrain(settings.profile)) {
        const bool natural=isLandscapeTerrain(settings.profile);
        if(!insideVerticalDomain(position.y))return BlockType::Air;
        if(position.y>height){
            const int waterHeight=isGeologicalTerrain(settings.profile)?geologyWaterHeight(sampleGeologyFields(settings,position.x,position.z),height):natural?SeaLevelY:height;
            if((settings.profile==TerrainProfile::GeologyV6 || settings.profile==TerrainProfile::GeologyV7 || settings.profile==TerrainProfile::GeologyV8 || settings.profile==TerrainProfile::GeologyV9) && position.y<waterHeight){
                const auto f=sampleGeologyFields(settings,position.x,position.z);
                if(f.fallBase!=-300 && position.y>f.fallBase)return BlockType::WaterFalling;
            }
            return position.y<=waterHeight?BlockType::Water:woodland(settings,position.x,position.z).at(position.y);
        }
        const bool surfaceEntry=!natural && isBiomeTerrain(settings.profile) &&
            sampleBiomeFields(settings.seed,position.x,position.z,biomeMode(settings.profile)).entranceCandidate;
        bool carveDepth=!isBiomeTerrain(settings.profile) || surfaceEntry || position.y<=height-6;
        if(carveDepth && (settings.profile==TerrainProfile::GeologyV7 || settings.profile==TerrainProfile::GeologyV8 || settings.profile==TerrainProfile::GeologyV9) &&
           position.y>=sampleGeologyFields(settings,position.x,position.z).sealY)carveDepth=false;
        if(carveDepth && position.y>=WorldMinimumY+3 && !protectedColumn(position.x,position.z)) {
            const auto axis=splitAxis(position.y,CaveStep);
            if(caveOpening(cavePlane(settings.seed,position.x,position.z,int(axis.cell)),
                           cavePlane(settings.seed,position.x,position.z,int(axis.cell)+1),int(axis.local)))return natural&&position.y<=-232&&gradientNoise2D(settings.seed^0x7137u,position.x,position.z,32)>38000?BlockType::Lava:BlockType::Air;
        }
        if(isGeologicalTerrain(settings.profile))return embeddedOre(geologySoilLayer(sampleGeologySoil(settings,position.x,position.z,height),position.y,height),settings.seed,position.x,position.y,position.z,height);
        if(position.y==height)return isBiomeTerrain(settings.profile)?groundSurface(settings,position.x,position.z,height):
            sampleClimate(settings.seed,position.x,position.z).biome==Biome::Drylands?BlockType::Dirt:BlockType::Grass;
        const auto top=natural?groundSurface(settings,position.x,position.z,height):BlockType::Grass;
        return position.y<=height-4||(natural&&top==BlockType::Stone)?BlockType::Stone:natural&&top==BlockType::Sand?BlockType::Sand:BlockType::Dirt;
    }
    if (position.y < 0 || position.y > height) return BlockType::Air;
    if ((settings.profile == TerrainProfile::Hollows || settings.profile == TerrainProfile::FrontierLegacy || settings.profile == TerrainProfile::Frontier) && carved(settings.seed,position))
        return BlockType::Air;
    if(settings.profile==TerrainProfile::FrontierLegacy && position.y==height){
        auto biome=sampleClimate(settings.seed,position.x,position.z).biome;
        return biome==Biome::Highlands?BlockType::Stone:biome==Biome::Drylands?BlockType::Dirt:BlockType::Grass;
    }
    if(settings.profile==TerrainProfile::Frontier && position.y==height)
        return groundSurface(settings,position.x,position.z,height);
    return materialAtDepth(settings,position.y,height);
}

bool sampleTerrainBlock(const TerrainSettings& settings,const GridPosition& position,BlockType& type) {
    int height=0;
    if (!sampleTerrainHeight(settings,position.x,position.z,height)) return false;
    type=terrainLayer(settings,position,height);
    return true;
}

bool sampleTerrainRange(const TerrainSettings& settings,int x,int z,int firstY,std::span<BlockType> output) {
 const auto lastWide=std::int64_t(firstY)+std::int64_t(output.size())-1;
 if(output.empty()||output.size()>513||lastWide>INT32_MAX||lastWide<INT32_MIN||!validTerrainSettings(settings))return false;
#ifdef VOXEL_STUDIO_RECIPES
 if(auto s=studio::study(settings)){
  const auto c=s->sample(x,z);
  const int wx=s->wx(x),wz=s->wz(z);
  for(std::size_t i=0;i<output.size();++i)output[i]=studio::cell(s->recipe,c,wx,firstY+int(i),wz);
  return true;
 }
#endif

 int height=0;if(!sampleTerrainHeight(settings,x,z,height))return false;
 if(!hasSignedTerrain(settings.profile)){
  for(std::size_t i=0;i<output.size();++i)output[i]=terrainLayer(settings,{x,int(std::int64_t(firstY)+i),z},height);
  return true;
 }
 std::fill(output.begin(),output.end(),BlockType::Air);
 int first=std::max(firstY,WorldMinimumY),last=std::min(int(lastWide),WorldMaximumY);
 if(first>last)return true;
 bool natural=isLandscapeTerrain(settings.profile);
 const auto soil=isGeologicalTerrain(settings.profile)?sampleGeologySoil(settings,x,z,height):GeologySoil{};
 const int waterHeight=isGeologicalTerrain(settings.profile)?soil.waterHeight:natural?SeaLevelY:height;
 auto top=isGeologicalTerrain(settings.profile)?soil.surface:isBiomeTerrain(settings.profile)?groundSurface(settings,x,z,height):sampleClimate(settings.seed,x,z).biome==Biome::Drylands?BlockType::Dirt:BlockType::Grass;
 const OakColumn tree=last>waterHeight?woodland(settings,x,z):OakColumn{};
 for(int y=first;y<=last;++y){
  if(y>height&&soil.fallBase!=-300&&y>soil.fallBase&&y<waterHeight){
   output[y-firstY]=BlockType::WaterFalling;
   continue;
  }
  if(y>height){output[y-firstY]=y<=waterHeight?BlockType::Water:tree.at(y);continue;}
  output[y-firstY]=isGeologicalTerrain(settings.profile)?embeddedOre(geologySoilLayer(soil,y,height),settings.seed,x,y,z,height):y==height?top:y<=height-4||(natural&&top==BlockType::Stone)?BlockType::Stone:natural&&top==BlockType::Sand?BlockType::Sand:BlockType::Dirt;
 }
 const bool entry=!natural&&isBiomeTerrain(settings.profile)&&sampleBiomeFields(settings.seed,x,z,biomeMode(settings.profile)).entranceCandidate;
 int end=std::min(last,isBiomeTerrain(settings.profile)&&!entry?height-6:height);
 if(settings.profile==TerrainProfile::GeologyV7 || settings.profile==TerrainProfile::GeologyV8 || settings.profile==TerrainProfile::GeologyV9)end=std::min(end,sampleGeologyFields(settings,x,z).sealY-1);
 int y=std::max(first,WorldMinimumY+3);
 if(y>end||protectedColumn(x,z))return true;
 const bool lava=natural&&y<=-232&&gradientNoise2D(settings.seed^0x7137u,x,z,32)>38000;
 int plane=int(splitAxis(y,CaveStep).cell),lower=cavePlane(settings.seed,x,z,plane);
 while(y<=end){
  int upper=cavePlane(settings.seed,x,z,plane+1),limit=std::min(end,(plane+1)*CaveStep-1);
  for(;y<=limit;++y)if(caveOpening(lower,upper,y-plane*CaveStep))output[y-firstY]=lava&&y<=-232?BlockType::Lava:BlockType::Air;
  lower=upper;++plane;
 }
 return true;
}
