// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Terrain.hpp"
#include <cstdint>

namespace {
struct LatticeAxis {
    std::int64_t cell;
    std::int64_t local;
};

// Floor division keeps the local coordinate nonnegative on both sides of zero.
LatticeAxis splitAxis(int coordinate) {
    const auto wide=static_cast<std::int64_t>(coordinate);
    LatticeAxis result{wide/TerrainLatticeSpacing,wide%TerrainLatticeSpacing};
    if (result.local<0) {--result.cell;result.local+=TerrainLatticeSpacing;}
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
} // namespace

bool validTerrainSettings(const TerrainSettings& settings) {
    return settings.minimumSurfaceY>=0
        && settings.maximumSurfaceY>=settings.minimumSurfaceY
        && settings.maximumSurfaceY<=TerrainMaximumSurfaceY;
}

bool sampleTerrainHeight(const TerrainSettings& settings,int x,int z,int& height) {
    if (!validTerrainSettings(settings)) return false;
    if (settings.minimumSurfaceY==settings.maximumSurfaceY) {
        height=settings.minimumSurfaceY;return true;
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

bool sampleTerrainBlock(const TerrainSettings& settings,const GridPosition& position,BlockType& type) {
    int height=0;
    if (!sampleTerrainHeight(settings,position.x,position.z,height)) return false;
    if (position.y<0 || position.y>height) type=BlockType::Air;
    else type=position.y==height?BlockType::Grass:BlockType::Dirt;
    return true;
}