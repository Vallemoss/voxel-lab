// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "MeshEditDemo.hpp"
#include "World.hpp"
#include <GLFW/glfw3.h>
#include <iostream>

namespace {

void toggleBlock(World& world, GridPosition block) {
    const BlockQuery query = queryBlock(world, block.x, block.y, block.z);
    if (query.status != BlockQueryStatus::Available) {
        std::cout << "Mesh demo: target region is missing; no block changed" << '\n';
        return;
    }
    const BlockType type = query.type == BlockType::Air ? BlockType::Grass : BlockType::Air;
    if (setBlock(world, block.x, block.y, block.z, type)) {
        std::cout << "Mesh demo: toggled block " << block.x << ',' << block.y << ',' << block.z << '\n';
    }
}

void toggleRegion(World& world) {
    const GridPosition region = {-1, 0, -1};
    if (findRegion(world, region) != nullptr) {
        removeRegion(world, region);
        std::cout << "Mesh demo: removed region -1,0,-1" << '\n';
        return;
    }
    if (!ensureRegion(world, region)) {
        std::cerr << "Mesh demo: region limit reached" << '\n';
        return;
    }
    // Restore the default fixture cells in this region, not a persisted snapshot
    for (int z = -2; z < 0; ++z) for (int x = -2; x < 0; ++x) {
        setBlock(world, x, 0, z, BlockType::Grass);
    }
    std::cout << "Mesh demo: recreated region -1,0,-1 with its default fixture cells" << '\n';
}

} // namespace

void updateMeshEditDemo(GLFWwindow* window, MeshEditDemoState& demo, World& world) {
    const int keys[4] = {GLFW_KEY_F5, GLFW_KEY_F6, GLFW_KEY_F7, GLFW_KEY_F8};
    for (int i = 0; i < 4; ++i) {
        const bool pressed = glfwGetKey(window, keys[i]) == GLFW_PRESS;
        const bool triggered = pressed && !demo.previous[i];
        demo.previous[i] = pressed;
        if (!triggered) continue;
        if (i == 0) toggleBlock(world, {0, 2, 0});
        if (i == 1) toggleBlock(world, {-1, 0, -1});
        if (i == 2) toggleRegion(world);
        if (i == 3 && !initializeTestWorld(world)) std::cerr << "Mesh demo: fixture reset failed" << '\n';
    }
}