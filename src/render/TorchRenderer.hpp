// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "TorchGeometry.hpp"
#include "diagnostics/Performance.hpp"
#include <glad/gl.h>
struct CameraState;
struct RendererState;
class TorchRenderer {
 GLuint program=0,vao=0,vbo=0,texture=0;
 GLuint flameProgram=0,flameVao=0,flameVbo=0,flameTexture=0;
 GLsizei placedFlames=0;
 GLsizei placedCount=0,heldCount=0;
 std::vector<TorchInstance> instances;
public:
 bool initialize();
 bool rebuild(const World&);
 void draw(const CameraState&,int width,int height,bool held,double seconds,RenderCounters&,const RendererState* scene=nullptr);
 void release();
 const std::vector<TorchInstance>& placed() const {return instances;}
};
