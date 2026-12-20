// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include <iostream>
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "src/Camera.hpp"
#include "src/Input.hpp"
#include "src/Renderer.hpp"
#include "src/World.hpp"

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
    initializeTestWorld(world);
    std::cout << "World grid: " << WorldWidth << "x" << WorldHeight << "x" << WorldDepth << "; cells: " << WorldCellCount << "; blocks: " << countBlocks(world) << '\n';
    RendererState renderer;
    if (!initializeRenderer(renderer)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    CameraState camera;
    resetCameraPose(camera);
    InputState input;
    attachInput(window, input);
    std::cout << "Controls: click to capture; WASD move; Space up; Shift down; Escape releases; R resets" << '\n';

    // Frame loop
    double previousTime = glfwGetTime();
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
            glfwWaitEventsTimeout(0.1);
            previousTime = glfwGetTime();
            continue;
        }
        drawFrame(renderer, camera, world, frameBufferWidth, frameBufferHeight);
        glfwSwapBuffers(window);
    }

    // Shutdown: release GPU resources before destroying the context
    detachInput(window, input);
    shutdownRenderer(renderer);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
