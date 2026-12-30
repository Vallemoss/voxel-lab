// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Atlas.hpp"
#include "stb_image.h"
#include <memory>
#include <utility>
#include <algorithm>
bool loadAtlasLayers(const char* path,int side,std::vector<unsigned char>& output) {
    if(!path || (side!=16 && side!=32 && side!=64))return false;
    int width=0,height=0,channels=0;
    stbi_set_flip_vertically_on_load(false);
    std::unique_ptr<unsigned char,decltype(&stbi_image_free)> pixels(
        stbi_load(path,&width,&height,&channels,STBI_rgb_alpha),&stbi_image_free);
    if(!pixels || width!=atlasWidth(side) || height!=atlasHeight(side))return false;
    std::vector<unsigned char> layers(AtlasActiveLayers*side*side*4);
    for(int layer=0;layer<AtlasActiveLayers;++layer)
        for(int y=0;y<side;++y){
            const int x=(layer%AtlasColumns)*atlasPitch(side)+AtlasGutter;
            const int yy=(layer/AtlasColumns)*atlasPitch(side)+AtlasGutter+side-1-y;
            auto begin=pixels.get()+(yy*width+x)*4;
            std::copy_n(begin,side*4,layers.data()+(layer*side*side+y*side)*4);
        }
    output=std::move(layers);return true;
}
