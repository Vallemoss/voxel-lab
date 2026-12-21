// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include <iostream>
#include <string>
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "src/Camera.hpp"
#include "src/Input.hpp"
#include "src/Renderer.hpp"
#include "src/World.hpp"
#include "src/Performance.hpp"
#include "src/Raycast.hpp"
#include "src/BlockEditing.hpp"
#include "src/SceneSpace.hpp"
#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
#include "src/MeshEditDemo.hpp"
#endif

int main() {

    // Platform startup
    int initializationResult = glfwInit();

    if (initializationResult == GLFW_FALSE) {
        std::cerr << "Failed to initialize GLFW" << '\n';
        return 1;
    }

    std::cout << "GLFW initialized successfully" << '\n';
    std::cout << "GLFW version: " << glfwGetVersionString() << '\n';

    // Window and OpenGL context
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow* window = glfwCreateWindow(960, 540, "Voxel Lab", nullptr, nullptr);

    if (window == nullptr) {
        std::cerr << "Failed to create window or OpenGL context" << '\n';
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // OpenGL function loading
    int loadedVersion = gladLoadGL(glfwGetProcAddress);
    if (loadedVersion == 0 || !GLAD_GL_VERSION_3_3) {
        std::cerr << "Failed to load OpenGL 3.3 functions" << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    int contextMajor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MAJOR);
    int contextMinor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MINOR);
    std::cout << "OpenGL context: " << contextMajor << "." << contextMinor << '\n';

    // Scene and controls
    World world;
    if (!initializeTestWorld(world)) {
        std::cerr << "Failed to initialize the test scene within the region limit" << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    std::cout << "Test scene: " << TestSceneWidth << "x" << TestSceneHeight << "x" << TestSceneDepth
        << "; origin: " << TestSceneOrigin.x << "," << TestSceneOrigin.y << "," << TestSceneOrigin.z
        << "; cells: " << TestSceneCellCount << "; blocks: " << countBlocks(world) << '\n';
    const std::size_t regionCount = countRegions(world);
    std::cout << "World storage: " << regionCount << " regions; " << regionCount * RegionChunkCount
        << " allocated chunks; " << regionCount * RegionCellCount << " cell capacity" << '\n';
    RendererState renderer;
    if (!initializeRenderer(renderer, world)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    CameraState camera;
    resetCameraPose(camera);
    InputState input;
    attachInput(window, input);
    std::cout << "Controls: click to capture; LMB break; RMB place; 1 Grass; 2 Dirt; WASD move; Space up; Shift down; Escape releases; R resets" << '\n';

#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
    MeshEditDemoState meshDemo;
    std::cout << "Mesh demo: F5 top block; F6 boundary block; F7 region; F8 reset fixture" << '\n';
#endif
    bool applicationFailed = false;
    bool selectionPrintWasDown = false;
    std::cout << "Selection: center aim; reach " << BlockSelectionReach << "; F9 prints the current result" << '\n';

    // Separate camera timing from measured presentation intervals
    PerformanceState performance;
    double previousTime = glfwGetTime();
    double previousFrameEnd = 0.0;
    bool hasFrameBaseline = false;
    bool performancePaused = false;
    glfwSetWindowTitle(window, "Voxel Lab | warming up");

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        glfwPollEvents();
        if (glfwWindowShouldClose(window) == GLFW_TRUE) {
            break;
        }
        const double now = glfwGetTime();
        const double elapsedSeconds = now - previousTime;
        previousTime = now;
        int frameBufferWidth = 0;
        int frameBufferHeight = 0;
        glfwGetFramebufferSize(window, &frameBufferWidth, &frameBufferHeight);
        if (!updateInput(window, input, camera, elapsedSeconds, frameBufferWidth, frameBufferHeight)) {
            if (!performancePaused) {
                resetPerformanceWindow(performance);
                glfwSetWindowTitle(window, "Voxel Lab | paused");
                performancePaused = true;
            }
            hasFrameBaseline = false;
            glfwWaitEventsTimeout(0.1);
            previousTime = glfwGetTime();
            continue;
        }
        if (performancePaused) {
            glfwSetWindowTitle(window, "Voxel Lab | warming up");
            performancePaused = false;
        }

#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
        updateMeshEditDemo(window, meshDemo, world);
#endif

        // Apply a fresh data query; the visual target is recalculated after synchronization
        if (input.editAction != EditAction::None) {
            const auto editOrigin = renderToWorldPoint({camera.position.x, camera.position.y, camera.position.z});
            const glm::vec3 editDirection = cameraForward(camera);
            const EditResult edit = applyBlockEdit(world, input.editAction, editOrigin,
                {editDirection.x, editDirection.y, editDirection.z}, input.placementType);
            std::cout << formatEditResult(edit) << '\n';
            if (edit.status == EditStatus::AllocationFailed) {
                applicationFailed = true;
                break;
            }
        }

        MeshUpdateStats meshUpdates;
        if (!synchronizeMeshes(renderer, world, meshUpdates)) {
            std::cerr << "Failed to synchronize changed chunk meshes" << '\n';
            applicationFailed = true;
            break;
        }
#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
        if (meshUpdates.queuedChunks != 0) {
            std::cout << "Mesh updates: queued " << meshUpdates.queuedChunks
                << "; rebuilt " << meshUpdates.rebuiltChunks << "; uploaded " << meshUpdates.uploadedMeshes
                << "; removed " << meshUpdates.removedMeshes << '\n';
        }
#endif
        // The camera uses render coordinates; the read-only query uses global block coordinates
        const auto origin = renderToWorldPoint({camera.position.x, camera.position.y, camera.position.z});
        const glm::vec3 forward = cameraForward(camera);
        const RaycastResult selection = castBlockRay(world, origin, {forward.x, forward.y, forward.z}, BlockSelectionReach);
        const bool printSelection = glfwGetKey(window, GLFW_KEY_F9) == GLFW_PRESS;
        if (printSelection && !selectionPrintWasDown) std::cout << "Selection: " << formatRaycastResult(selection)
            << " | framebuffer " << frameBufferWidth << 'x' << frameBufferHeight << '\n';
        selectionPrintWasDown = printSelection;
        const RenderCounters counters = drawFrame(renderer, camera, selection, frameBufferWidth, frameBufferHeight);
        glfwSwapBuffers(window);
        const double frameEnd = glfwGetTime();

        // Swap-return cadence includes event/input/render work and presentation waits
        if (hasFrameBaseline) {
            recordFrameSample(performance, frameEnd - previousFrameEnd, counters);
            if (performanceReportReady(performance)) {
                const std::string title = formatPerformanceTitle(performance.window) + " | " + formatRaycastResult(selection) + " | place " + (input.placementType == BlockType::Grass ? "Grass" : "Dirt");
                glfwSetWindowTitle(window, title.c_str());
                resetPerformanceWindow(performance);
            }
        }
        previousFrameEnd = frameEnd;
        hasFrameBaseline = true;
    }

    std::cout << "Performance summary (active sampled intervals): " << formatPerformanceTitle(performance.session) << " | samples " << performance.session.sampleCount << '\n';

    // Shutdown: release GPU resources before destroying the context
    detachInput(window, input);
    shutdownRenderer(renderer);
    glfwDestroyWindow(window);
    glfwTerminate();
    return applicationFailed ? 1 : 0;
}