// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TerrainScene.hpp"
#include "PlayerPhysics.hpp"
#include <new>

namespace {
bool supportedSceneLayout() {
    return ChunkSize==16 && RegionWidth==2 && RegionHeight==2 && RegionDepth==2
        && WorldRegionLimit>=TerrainSceneRegionCount;
}

bool placeOnColumn(const World& world,int x,int z,PlayerBody& player,TerrainSpawnResult& result) {
    for (int y=TerrainSceneKnownTop;y>=0;--y) {
        const auto cell=queryBlock(world,x,y,z);++result.queriedCells;
        if (cell.status!=BlockQueryStatus::Available) return false;
        if (cell.type==BlockType::Air) continue;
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
        // Eight known regions provide lateral Air padding and clearance above Y=31.
        for (int y:{0,1})for (int z:{-1,0})for (int x:{-1,0})
            if (!ensureRegion(*world,{x,y,z})) return nullptr;
        for (int z=-TerrainSceneHalfSize;z<TerrainSceneHalfSize;++z) {
            for (int x=-TerrainSceneHalfSize;x<TerrainSceneHalfSize;++x) {
                int height=0;
                if (!sampleTerrainHeight(settings,x,z,height)) return nullptr;
                for (int y=0;y<=height;++y)
                    if (!setBlock(*world,x,y,z,y==height?BlockType::Grass:BlockType::Dirt)) return nullptr;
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