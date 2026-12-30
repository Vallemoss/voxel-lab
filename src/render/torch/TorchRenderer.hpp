// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "TorchGeometry.hpp"
#include "TorchSmoke.hpp"
#include "diagnostics/Performance.hpp"
#include <glad/gl.h>
#include <map>
#include <string>
struct CameraState;
struct RendererState;
class TorchRenderer {
 std::map<GLuint,std::map<std::string,GLint,std::less<>>> uniformLocations;
 std::size_t uniformQueries=0;
 GLint uniform(GLuint,const char*);
 GLuint program=0,vao=0,vbo=0,texture=0;
 GLuint flameProgram=0,flameVao=0,flameVbo=0,flameInstances=0,flameTexture=0;
 GLuint smokeProgram=0,smokeVao=0,smokeVbo=0,smokeTexture=0;
 std::array<std::array<GLint,2>,8> flameRanges{};
 unsigned smokeCount=0,smokeSources=0;
 std::size_t prototypeBytes=0;
 GLsizei placedCount=0,heldCount=0;
 std::vector<TorchInstance> instances;
public:
 std::size_t uniformQueryCount()const{return uniformQueries;}
 bool initialize();
 bool rebuild(const World&);
 bool rebuild(const std::vector<TorchInstance>&);
 void draw(const CameraState&,int width,int height,bool held,double seconds,RenderCounters&,const RendererState* scene=nullptr);
 void release();
 const std::vector<TorchInstance>& placed() const {return instances;}
 unsigned lastSmokeParticles()const{return smokeCount;}
 unsigned lastSmokeSources()const{return smokeSources;}
 std::size_t flamePrototypeBytes()const{return prototypeBytes;}
};
