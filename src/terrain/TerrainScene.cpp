// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainScene.hpp"
#include "TerrainChunk.hpp"
#include "player/PlayerPhysics.hpp"
#include <new>
#include <algorithm>
#include <limits>
#include "ViewDistance.hpp"

namespace {
bool supportedSceneLayout() {
    return ChunkSize==16 && TerrainSceneHalfSize%ChunkSize==0 && RegionWidth==2 && RegionHeight==2 && RegionDepth==2
        && WorldRegionLimit>=TerrainSceneRegionCount;
}

bool placeOnColumn(const World& world,int x,int z,PlayerBody& player,TerrainSpawnResult& result) {
    int top=TerrainSceneKnownTop,bottom=0;
    if(world.minimumY==WorldMinimumY && world.maximumY==WorldMaximumY) {
    top=std::numeric_limits<int>::min();bottom=std::numeric_limits<int>::max();
    const auto column=splitChunkPosition(splitBlockPosition({x,0,z}).chunk).region;
    for(const auto& [key,region]:world.regions) {
        (void)region;
        if(key[0]!=column.x || key[2]!=column.z)continue;
        const auto lo=std::int64_t(key[1])*RegionHeight*ChunkSize;
        const auto hi=lo+RegionHeight*ChunkSize-1;
        if(lo<std::numeric_limits<int>::min() || hi>std::numeric_limits<int>::max())continue;
        bottom=std::min(bottom,int(lo));top=std::max(top,int(hi));
    }
    top=std::min(top,world.maximumY);bottom=std::max(bottom,world.minimumY);
    if(top==std::numeric_limits<int>::min())return false;
    }
    for (std::int64_t yy=top;yy>=bottom;--yy) {
        const int y=static_cast<int>(yy);
        const auto cell=queryBlock(world,x,y,z);++result.queriedCells;
        if (cell.status!=BlockQueryStatus::Available) return false;
        if (cell.type==BlockType::Air) continue;
        if(isFluid(cell.type))return false;
        PlayerBody candidate=player;
        candidate.feet={static_cast<double>(x),static_cast<double>(y)+0.5,static_cast<double>(z)};
        Aabb box;CollisionVector eye;
        if (!playerBounds(candidate,box) || !playerEyePosition(candidate,eye)) return false;
        const auto clearance=queryWorldBox(world,box);
        result.queriedCells+=clearance.queriedCells;
        if (clearance.status!=CollisionStatus::Clear) return false;
        const auto support=sweepWorldAxis(world,box,1,-PlayerGroundProbe);
        result.queriedCells+=support.collision.queriedCells;
        if (support.collision.status!=CollisionStatus::Solid || support.distance!=0.0) return false;
        player=candidate;return true;
    }
    return false;
}
} // namespace

std::unique_ptr<World> createTerrainWorld(const TerrainSettings& settings) {
    if (!validTerrainSettings(settings) || !supportedSceneLayout()) return nullptr;
    try {
        auto world=std::make_unique<World>();
        const int lower=terrainOriginLowerRegion(settings);
        if(hasSignedTerrain(settings.profile)){world->minimumY=WorldMinimumY;world->maximumY=WorldMaximumY;}
        for (int y:{lower,lower+1})for (int z:{-1,0})for (int x:{-1,0})
            if (!ensureRegion(*world,{x,y,z})) return nullptr;
        // The footprint is chunk-aligned; newly allocated cells start as known Air.
        const int firstChunk=-TerrainSceneHalfSize/ChunkSize;
        const int endChunk=TerrainSceneHalfSize/ChunkSize;
        const int firstChunkY=hasSignedTerrain(settings.profile)?lower*RegionHeight:0;
        const int lastChunkY=hasSignedTerrain(settings.profile)?(lower+2)*RegionHeight-1:settings.maximumSurfaceY/ChunkSize;
        for (int cy=firstChunkY;cy<=lastChunkY;++cy)for (int cz=firstChunk;cz<endChunk;++cz)
            for (int cx=firstChunk;cx<endChunk;++cx) {
                Chunk generated;
                if (sampleTerrainChunk(settings,{cx,cy,cz},generated)!=TerrainChunkStatus::Ready) return nullptr;
                for (int y=0;y<ChunkSize;++y)for (int z=0;z<ChunkSize;++z)for (int x=0;x<ChunkSize;++x) {
                    const auto type=getChunkBlock(generated,x,y,z);
                    // This is a fresh World: Air needs no write, and solids use tracked mutation.
                    if (type!=BlockType::Air && !setBlock(*world,cx*ChunkSize+x,cy*ChunkSize+y,cz*ChunkSize+z,type))
                        return nullptr;
                }
            }
        return world;
    } catch (const std::bad_alloc&) {
        // Local ownership releases partial data before returning failure.
        return nullptr;
    }
}

TerrainSpawnResult trySpawnTerrainPlayer(const World& world,PlayerBody& player) {
    TerrainSpawnResult result;
    // A reset may recover an invalid old position; validate body dimensions at a neutral pose.
    PlayerBody shape=player;shape.feet={0.0,0.0,0.0};Aabb box;CollisionVector eye;
    if (!supportedSceneLayout() || !playerBounds(shape,box) || !playerEyePosition(shape,eye)) return result;
    result.status=TerrainSpawnStatus::NoSafePosition;
    for (int radius=0;radius<=TerrainSceneHalfSize;++radius) {
        for (int z=-radius;z<=radius;++z)for (int x=-radius;x<=radius;++x) {
            if (radius!=0 && x>-radius && x<radius && z>-radius && z<radius) continue;
            if (x<-TerrainSceneHalfSize || x>=TerrainSceneHalfSize || z<-TerrainSceneHalfSize || z>=TerrainSceneHalfSize) continue;
            ++result.testedColumns;
            if (placeOnColumn(world,x,z,player,result)) {
                result.status=TerrainSpawnStatus::Placed;return result;
            }
        }
    }
    return result;
}
