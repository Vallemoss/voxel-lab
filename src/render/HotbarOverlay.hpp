// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "player/Hotbar.hpp"
#include <glad/gl.h>
#include <array>
inline constexpr int HotbarLogicalWidth=332,HotbarLogicalHeight=52;
struct HotbarArea {int x=0,y=0,scale=0;};
inline HotbarArea hotbarArea(int w,int h,int reservedRight=0) {
 w-=std::max(0,reservedRight);
 if(w<352||h<88)return {};
 const int scale=std::min({4,w/352,h/160+1});
 return {(w-HotbarLogicalWidth*scale)/2,8,scale};
}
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
