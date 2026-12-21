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

void restoreFixtureBlock(World& world, const GridPosition& region, const GridPosition& block, BlockType type) {
    const auto owner = splitChunkPosition(splitBlockPosition(block).chunk).region;
    if (samePosition(owner, region)) setBlock(world, block.x, block.y, block.z, type);
}

void toggleRegion(World& world) {
    const GridPosition region = splitChunkPosition(splitBlockPosition(TestSceneOrigin).chunk).region;
    if (findRegion(world, region) != nullptr) {
        removeRegion(world, region);
        std::cout << "Mesh demo: removed region " << region.x << ',' << region.y << ',' << region.z << '\n';
        return;
    }
    if (!ensureRegion(world, region)) {
        std::cerr << "Mesh demo: region limit reached" << '\n';
        return;
    }
    // Restore only this region's default cells; other regions retain their edits
    for (int z = 0; z < TestSceneDepth; ++z) for (int x = 0; x < TestSceneWidth; ++x) {
        restoreFixtureBlock(world, region, {TestSceneOrigin.x + x, TestSceneOrigin.y, TestSceneOrigin.z + z}, BlockType::Grass);
    }
    const int centerX = TestSceneOrigin.x + TestSceneWidth / 2;
    const int centerZ = TestSceneOrigin.z + TestSceneDepth / 2;
    restoreFixtureBlock(world, region, {centerX, TestSceneOrigin.y + 1, centerZ}, BlockType::Dirt);
    restoreFixtureBlock(world, region, {centerX, TestSceneOrigin.y + 2, centerZ}, BlockType::Grass);
    std::cout << "Mesh demo: recreated region " << region.x << ',' << region.y << ',' << region.z << " with its default fixture cells" << '\n';
}

} // namespace

void updateMeshEditDemo(GLFWwindow* window, MeshEditDemoState& demo, World& world) {
    const int keys[4] = {GLFW_KEY_F5, GLFW_KEY_F6, GLFW_KEY_F7, GLFW_KEY_F8};
    for (int i = 0; i < 4; ++i) {
        const bool pressed = glfwGetKey(window, keys[i]) == GLFW_PRESS;
        const bool triggered = pressed && !demo.previous[i];
        demo.previous[i] = pressed;
        if (!triggered) continue;
        if (i == 0) toggleBlock(world, {TestSceneOrigin.x + TestSceneWidth / 2, TestSceneOrigin.y + 2, TestSceneOrigin.z + TestSceneDepth / 2});
        if (i == 1) toggleBlock(world, {TestSceneOrigin.x + TestSceneWidth / 2 - 1, TestSceneOrigin.y, TestSceneOrigin.z + TestSceneDepth / 2 - 1});
        if (i == 2) toggleRegion(world);
        if (i == 3 && !initializeTestWorld(world)) std::cerr << "Mesh demo: fixture reset failed" << '\n';
    }
}