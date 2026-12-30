// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Preview.hpp"
#include "player/PlayerPhysics.hpp"
#include "world/World.hpp"
#include <cmath>
#include <climits>
namespace studio {
class Play {
    World world;
    GridPosition center{};
    bool loaded = false;
    // Cover the maximum displacement of a single physics update, including headroom.
    bool sync() {
        GridPosition here{int(std::floor(body.feet[0])), int(std::floor(body.feet[1])),
                          int(std::floor(body.feet[2]))};
        if (loaded && samePosition(center, here))
            return true;
        loaded = false;
        center = here;
        clearWorld(world);
        world.changes = {};
        for (int y = here.y - 5; y <= here.y + 6; y++)
            for (int z = here.z - 3; z <= here.z + 3; z++)
                for (int x = here.x - 3; x <= here.x + 3; x++) {
                    auto t = x < 0 || z < 0 || x >= scene->side || z >= scene->side ? BlockType::Stone
                                                                                    : scene->at(x, y, z);
                    auto key = splitChunkPosition(splitBlockPosition({x, y, z}).chunk).region;
                    if (!ensureRegion(world, key))
                        return false;
                    if (t != BlockType::Air &&
                        !setRegionBlock(world.regions.at({key.x, key.y, key.z}), x, y, z, t))
                        return false;
                }
        loaded = true;
        return true;
    }

  public:
    Snapshot scene;
    PlayerBody body;
    PlayerPhysicsState physics;
    bool enter(Snapshot p) {
        if (!p || p->step != 1)
            return false;
        int best = INT_MAX;
        PlayerBody spawn;
        for (int z = 1; z < p->side - 1; z++)
            for (int x = 1; x < p->side - 1; x++) {
                auto c = p->columns[x + z * p->side];
                int y = c.height;
                int d = (x - 64) * (x - 64) + (z - 64) * (z - 64);
                if (d >= best || c.water > y || !isCollidableBlock(p->at(x, y, z)) ||
                    p->at(x, y + 1, z) != BlockType::Air || p->at(x, y + 2, z) != BlockType::Air)
                    continue;
                best = d;
                spawn.feet = {double(x), y + .5, double(z)};
            }
        if (best == INT_MAX)
            return false;
        body = spawn;
        physics = {};
        scene = std::move(p);
        loaded = false;
        return sync();
    }
    bool move(double x, double z, bool jump, bool swim, double dt) {
        return scene && sync() &&
               advancePlayerPhysics(world, body, physics, {x, 0, z}, jump, dt, CollisionDefaultCellLimit,
                                    swim)
                       .status == PlayerPhysicsStatus::Completed;
    }
};
} // namespace studio
