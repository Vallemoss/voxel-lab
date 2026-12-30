// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Preview.hpp"
#include <glad/gl.h>
#include <glm/glm.hpp>
namespace studio {
struct View {
    GLsizei solidCount = 0;
    GLuint program = 0, vao = 0, vbo = 0, ebo = 0, atlas = 0, color = 0, depth = 0, fbo = 0;
    int w = 0, h = 0;
    float angle = .62f, pitch = .78f, distance = 216;
    glm::vec3 focus = {63.5f, 0, 63.5f};
    Snapshot shown;
    bool walking = false;
    glm::vec3 eyes{}, direction{};
    bool init();
    void upload(Snapshot);
    bool draw(int width, int height);
    ~View();
};
} // namespace studio
