// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_RENDERER_HPP
#define VOXEL_LAB_RENDERER_HPP

#include <glad/gl.h>
#include "Mesh.hpp"
#include "Performance.hpp"

struct CameraState;

// Passive handle records; RendererState alone owns and releases these objects
struct GpuChunkMesh {
    GridPosition chunk;
    std::array<float, 3> translation{};
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    std::array<IndexRange, BlockMaterialCount> materials{};
    std::size_t representedBlocks = 0;
};

struct RendererState {
    GLuint shaderProgram = 0;
    GLuint blockTextures[BlockMaterialCount] = {};
    GLint modelLocation = -1;
    GLint viewLocation = -1;
    GLint projectionLocation = -1;
    std::vector<GpuChunkMesh> meshes;
    float verticalFovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    RendererState() = default;
    RendererState(const RendererState&) = delete;
    RendererState& operator=(const RendererState&) = delete;
};

// Fresh state, current context and loaded GLAD; snapshot World once
bool initializeRenderer(RendererState& renderer, const World& world);
RenderCounters drawFrame(const RendererState& renderer, const CameraState& camera, int frameBufferWidth, int frameBufferHeight);
// Release partial or complete state while its context is still current
void shutdownRenderer(RendererState& renderer);

#endif