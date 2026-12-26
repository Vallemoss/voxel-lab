// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <glad/gl.h>
#include <iostream>
inline GLuint makeRenderProgram(const char* vertex,const char* fragment) {
 GLuint shaders[2]{};
 const char* sources[]{vertex,fragment};
 const GLenum types[]{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER};
 for(int i=0;i<2;++i) {
  shaders[i]=glCreateShader(types[i]);glShaderSource(shaders[i],1,&sources[i],nullptr);glCompileShader(shaders[i]);
  GLint ok=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&ok);
  if(!ok){char log[2048]{};glGetShaderInfoLog(shaders[i],2048,nullptr,log);std::cerr<<log;
   for(auto s:shaders)if(s)glDeleteShader(s);
   return 0;}
 }
 GLuint p=glCreateProgram();for(auto s:shaders)glAttachShader(p,s);glLinkProgram(p);
 for(auto s:shaders){glDetachShader(p,s);glDeleteShader(s);}
 GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);
 if(!ok){char log[2048]{};glGetProgramInfoLog(p,2048,nullptr,log);std::cerr<<log;glDeleteProgram(p);return 0;}return p;
}
