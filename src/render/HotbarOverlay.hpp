// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "player/Hotbar.hpp"
#include <glad/gl.h>
#include <array>
#include "HotbarLayout.hpp"
// Original concept pixels stay on the GPU; only selection, label UVs and opacity change.
class HotbarOverlay {
 GLuint program=0,vao=0;
 std::array<GLuint,3> textures{};
 GLint areaLocation=-1,sourceLocation=-1,opacityLocation=-1;
public:
 bool initialize();
 void draw(const Hotbar&,int width,int height,int reservedRight=0) const;
 void release();
};
