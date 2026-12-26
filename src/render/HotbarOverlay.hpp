// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "player/Hotbar.hpp"
#include <glad/gl.h>
#include <vector>
struct HotbarArea {int x=0,y=0,scale=0;};
inline HotbarArea hotbarArea(int w,int h,int reservedRight=0) {
 w-=std::max(0,reservedRight);
 if(w<344||h<88)return {};
 const int scale=std::min({3,w/360,h/240+1});
 return {(w-344*scale)/2,8,scale};
}
// One cached icon raster and one blended quad. No per-frame item-model rendering.
class HotbarOverlay {
 GLuint program=0,vao=0,texture=0;
 unsigned lastSlot=99;int lastAlpha=-1;
 std::vector<unsigned char> base,pixels;
public:
 bool initialize();
 void draw(const Hotbar&,int width,int height,int reservedRight=0);
 void release();
};
