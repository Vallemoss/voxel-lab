// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_RENDERER_HPP
#define VOXEL_LAB_RENDERER_HPP

#include <glad/gl.h>
#include "Performance.hpp"

struct CameraState;
struct World;

// GPU resources and projection settings
struct RendererState {
    GLuint shaderProgram = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLuint blockTextures[3] = {};
    GLint modelLocation = -1;
    GLint viewLocation = -1;
    GLint projectionLocation = -1;
    // Perspective settings: degrees and world units
    float verticalFovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    RendererState() = default;
    // Copying handles would duplicate ownership, not GPU resources
    RendererState(const RendererState&) = delete;
    RendererState& operator=(const RendererState&) = delete;
};

// Requires a current context, loaded GLAD and a fresh state
bool initializeRenderer(RendererState& renderer);
RenderCounters drawFrame(const RendererState& renderer, const CameraState& camera, const World& world, int frameBufferWidth, int frameBufferHeight);
// Release partial or complete state before destroying its context
void shutdownRenderer(RendererState& renderer);

#endif
