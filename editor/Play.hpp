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
                    auto t = y > 300 || y < -256 || x < 0 || z < 0 || x >= scene->side || z >= scene->side
                                 ? BlockType::Stone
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
        if (!p || p->step != 1 || p->blocks.size() != 128 * 128 * 513 || p->columns.size() != 128 * 128)
            return false;
        PlayerBody spawn;
        const int cx = p->side / 2;
        const auto c = p->columns[cx + p->side * cx];
        spawn.feet = {double(cx), c.water + 3.5, double(cx)};
        body = spawn;
        physics = {};
        setPlayerFlying(physics, true);
        scene = std::move(p);
        loaded = false;
        return sync();
    }
    bool fly(double x, double y, double z, double dt) {
        if (!scene || !std::isfinite(dt) || dt < 0)
            return false;
        const double speed = PlayerFlightSpeed / std::max(1., std::hypot(x, y, z));
        // Two collision-checked flight steps preserve the runtime velocity limit.
        for (int i = 0; i < 2; ++i) {
            if (!sync() ||
                advancePlayerPhysics(world, body, physics, {x * speed, y * speed, z * speed}, false, dt)
                        .status != PlayerPhysicsStatus::Completed)
                return false;
        }
        return true;
    }
};
} // namespace studio
