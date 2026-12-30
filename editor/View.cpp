// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "View.hpp"
#include <algorithm>
#include <GLFW/glfw3.h>
#include "render/materials/Atlas.hpp"
#include "render/ShaderProgram.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
namespace studio {
bool View::init() {
    program = makeRenderProgram(R"gl(#version 330 core
 layout(location=0) in vec3 pos;
 layout(location=1) in vec2 st;
 layout(location=2) in uint flags;
 uniform mat4 vp;
 out vec2 uv;
 flat out int layer;
 flat out float shade;
 void main(){
 gl_Position=vp*vec4(pos,1);
 uv=st; layer=int((flags>>3u)&255u);
 float ao=((flags>>11u)&15u)>0u?1.0:.76;
 float sun[6]=float[6](.75,.63,1.,.48,.86,.62);
 shade=ao*sun[int(flags&7u)];
 })gl",
                                R"gl(#version 330 core
 in vec2 uv;
 flat in int layer;
 flat in float shade;
 uniform sampler2DArray atlas;
 uniform float seconds;
 uniform bool submerged;
 out vec4 color;
 void main(){
 vec4 sampleColor=texture(atlas,vec3(uv,float(layer)));
 if(layer>=16&&layer<=21&&sampleColor.a<.45)discard;
 vec3 tex=sampleColor.rgb;
 float alpha=1.;
 if(layer==14){
 vec3 a=texture(atlas,vec3(uv*.45+vec2(.025,.042)*seconds,14.)).rgb;
 vec3 b=texture(atlas,vec3(uv.yx*.73-vec2(.055,.019)*seconds,14.)).rgb;
 tex=mix(.5*(a+b),vec3(.055,.56,.68),.54);
 alpha=.48;
 }
 vec3 lit=tex*shade;
 if(submerged)lit=mix(lit,vec3(.025,.29,.34),.24+.73*(1.-exp(-.061/gl_FragCoord.w)));
 color=vec4(lit,alpha);
 })gl");
    std::vector<unsigned char> data;
    if (!program || !loadAtlasLayers(STUDIO_ATLAS, 16, data))
        return false;
    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D_ARRAY, atlas);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, 16, 16, AtlasActiveLayers, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 data.data());
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(HorizonVertex), nullptr);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(HorizonVertex),
                          (void *)offsetof(HorizonVertex, u));
    glVertexAttribIPointer(2, 1, GL_UNSIGNED_INT, sizeof(HorizonVertex),
                           (void *)offsetof(HorizonVertex, flags));
    for (int i = 0; i < 3; i++)
        glEnableVertexAttribArray(i);
    glBindVertexArray(0);
    glGenFramebuffers(1, &fbo);
    glGenTextures(1, &color);
    glGenRenderbuffers(1, &depth);
    return glGetError() == GL_NO_ERROR;
}
void View::upload(Snapshot next) {
    const bool resetFocus =
        !shown || shown->recipe.x != next->recipe.x || shown->recipe.z != next->recipe.z;
    shown = std::move(next);
    const auto &g = shown->geometry;
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, g.vertices.size() * sizeof(HorizonVertex), g.vertices.data(),
                 GL_STATIC_DRAW);
    std::vector<std::uint32_t> sorted = g.indices;
    // All three vertices of each triangle have the same atlas layer.
    auto middle = std::stable_partition(sorted.begin(), sorted.end(),
                                        [&](auto i) { return ((g.vertices[i].flags >> 3) & 255) != 14; });
    solidCount = GLsizei(middle - sorted.begin());
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sorted.size() * sizeof(std::uint32_t), sorted.data(),
                 GL_STATIC_DRAW);
    glBindVertexArray(0);
    if (resetFocus)
        focus.y = (shown->low + shown->high) * .5f;
}
bool View::draw(int width, int height) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    if (w != width || h != height) {
        w = width;
        h = height;
        glBindTexture(GL_TEXTURE_2D, color);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return false;
        }
    }
    glViewport(0, 0, w, h);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glClearColor(.095, .155, .163, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    const glm::vec3 eye =
        focus + distance * glm::vec3(sin(angle) * cos(pitch), sin(pitch), cos(angle) * cos(pitch));
    auto vp = glm::perspectiveRH_NO(glm::radians(48.f), float(w) / h, .08f, 1200.f) *
              glm::lookAtRH(eye, focus, {0, 1, 0});
    if (walking)
        vp = glm::perspectiveRH_NO(glm::radians(70.f), float(w) / h, .045f, 600.f) *
             glm::lookAtRH(eyes, eyes + direction, {0, 1, 0});
    glUseProgram(program);
    glUniformMatrix4fv(glGetUniformLocation(program, "vp"), 1, GL_FALSE, glm::value_ptr(vp));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, atlas);
    glUniform1f(glGetUniformLocation(program, "seconds"), float(std::fmod(glfwGetTime(), 3600.)));
    const auto camera = walking ? eyes : eye;
    const int ix = int(std::floor((camera.x + .5f) / shown->step)),
              iz = int(std::floor((camera.z + .5f) / shown->step));
    const int iy = int(std::floor(camera.y + .5f));
    const bool submerged =
        isWater(shown->at(ix, iy, iz)) && (camera.y < iy + .4f || isWater(shown->at(ix, iy + 1, iz)));
    glUniform1i(glGetUniformLocation(program, "submerged"), submerged);
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, solidCount, GL_UNSIGNED_INT, nullptr);
    const GLsizei water = GLsizei(shown->geometry.indices.size()) - solidCount;
    if (water) {
        // Resolve the nearest liquid surface before compositing it once over the opaque bed.
        auto offset = reinterpret_cast<void *>(std::size_t(solidCount) * sizeof(std::uint32_t));
        glDisable(GL_CULL_FACE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDrawElements(GL_TRIANGLES, water, GL_UNSIGNED_INT, offset);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthFunc(GL_EQUAL);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glDrawElements(GL_TRIANGLES, water, GL_UNSIGNED_INT, offset);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }
    glBindVertexArray(0);
    glUseProgram(0);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}
View::~View() {
    glDeleteProgram(program);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteTextures(1, &color);
    glDeleteTextures(1, &atlas);
    glDeleteRenderbuffers(1, &depth);
    glDeleteFramebuffers(1, &fbo);
}
} // namespace studio
