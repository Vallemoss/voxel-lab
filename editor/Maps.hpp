// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Preview.hpp"
#include <glad/gl.h>
#include <algorithm>
#include <array>
namespace studio {
struct Maps {
    using RGB = std::array<unsigned char, 3>;
    GLuint surface = 0, cut = 0;
    Snapshot source;
    int row = -1;
    bool noise = false, hydrology = false, recharge = false;
    ~Maps() {
        glDeleteTextures(1, &surface);
        glDeleteTextures(1, &cut);
    }
    static RGB color(BlockType t) {
        switch (t) {
        case BlockType::Grass:
            return {156, 191, 76};
        case BlockType::Sand:
            return {236, 198, 123};
        case BlockType::WaterFalling:
        case BlockType::Water:
            return {44, 155, 193};
        case BlockType::Dirt:
            return {158, 98, 61};
        case BlockType::Gravel:
            return {161, 150, 136};
        case BlockType::Stone:
            return {124, 113, 112};
        default:
            return {20, 34, 37};
        }
    }
    static void upload(GLuint &tex, int w, int h, const std::vector<RGB> &data) {
        if (!tex)
            glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    }
    void refresh(Snapshot p, int z, bool field, bool water, bool showRecharge) {
        int n = p->side;
        const bool modeChanged=hydrology!=water;
        if (source != p || noise != field || modeChanged || recharge!=showRecharge) {
            std::vector<RGB> pixels;
            for (auto c : p->columns) {
                if(water){
                    if(showRecharge){
                        int r=c.recharge;
                        pixels.push_back(r<0 ? RGB{32,53,53} :
                            RGB{static_cast<unsigned char>(204-r*3/4),
                                static_cast<unsigned char>(120+r/2),
                                static_cast<unsigned char>(58+r*3/4)});
                    }
                    else if(c.inlet)pixels.push_back({116,207,254});
                    else if(c.seep)pixels.push_back({139,224,117});
                    else if(c.perched)pixels.push_back({255,148,110});
                    else if(c.vent)pixels.push_back({255,199,98});
                    else if(c.lake)pixels.push_back({64,237,218});
                    else if(c.aquiferTop!=-300)pixels.push_back({181,139,255});
                    else if(c.water>c.height)pixels.push_back(color(BlockType::Water));
                    else pixels.push_back({32,53,53});
                    continue;
                }
                float t = field ? std::clamp(.5f + c.noise / 24.f, 0.f, 1.f)
                                : float(c.height - p->low) / std::max(1, p->high - p->low);
                auto channel = [&](int a, int b) { return static_cast<unsigned char>(a + (b - a) * t); };
                pixels.push_back(!field && c.water > c.height
                                     ? color(BlockType::Water)
                                     : RGB{channel(36, 246), channel(89, 212), channel(60, 142)});
            }
            upload(surface, n, n, pixels);
            noise = field;
            hydrology = water;
            recharge = showRecharge;
        }
        if (source != p || row != z || modeChanged) {
            std::vector<RGB> pixels;
            for (int y = 256; y >= -256; y--)
                for (int x = 0; x < n; x++) {
                    auto rgb=color(p->at(x,y,z));
                    if(water){
                        switch(p->section(x,y,z)){
                        case Preview::Section::Dry: rgb={212,157,100};break;
                        case Preview::Section::Saturated: rgb={181,139,255};break;
                        case Preview::Section::Perched: rgb={69,229,204};break;
                        case Preview::Section::Rock: rgb={77,83,85};break;
                        default: break;
                        }
                    }
                    pixels.push_back(rgb);
                }
            upload(cut, n, 513, pixels);
            row = z;
        }
        source = std::move(p);
    }
};
} // namespace studio
