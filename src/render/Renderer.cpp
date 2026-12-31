// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Renderer.hpp"
#include "stb_image.h"
#include "render/lighting/VoxelLightShader.hpp"
#include <string>
#include "render/vegetation/FeatureRenderer.hpp"
#include "render/water/FluidRenderer.hpp"
#include "render/water/WaterEffectRenderer.hpp"
#include "render/materials/Atlas.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/horizon/HorizonFog.hpp"
#include "diagnostics/DebugView.hpp"
#include "render/materials/TextureQuality.hpp"
#include "render/geometry/PackedVertex.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "diagnostics/LoadingTimings.hpp"
#include "render/geometry/Frustum.hpp"
#include "app/Camera.hpp"
#include "world/World.hpp"
#include "world/Torch.hpp"
#include "SceneSpace.hpp"

#include <iostream>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <limits>
#include <new>
#include <type_traits>
#include <algorithm>

namespace {

// Shader compilation
GLuint compileShader (GLenum shaderType, const char* source) {
    if (source == nullptr) {
        std::cerr << "Shader source is null" << '\n';
        return 0;
    }
    GLuint shader = glCreateShader(shaderType);
    if (shader == 0) {
        std::cerr << "Failed to create shader object" << '\n';
        return 0;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE) {
        char log[1024] = {};
        glGetShaderInfoLog(shader, 1024, nullptr, log);
        std::cerr << "Shader compilation failed: (Type " << shaderType << "):\n" << log << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

// Shader program linking
GLuint createShaderProgram(const char* vertexSource, const char* fragmentSource) {
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    if (vertexShader == 0) {
        return 0;
    }

    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return 0;
    }

    GLuint program = glCreateProgram();
    if (program == 0) {
        std::cerr << "Failed to create shader program" << '\n';
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);

    // The linked program no longer needs the shader objects
    glDetachShader(program, vertexShader);
    glDetachShader(program, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (linked == GL_FALSE) {
        char log[1024] = {};
        glGetProgramInfoLog(program, 1024, nullptr, log);
        std::cerr << "Shader program linking failed:\n" << log << '\n';
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

// Block texture loading
GLuint loadBlockAtlas(TextureQuality quality) {
    const int side=textureSize(quality,AssetDensity::Environment);
    const std::string path=std::string("assets/textures/")+textureQualityName(quality)+"/atlas.png";
    std::vector<unsigned char> layers;
    if(!loadAtlasLayers(path.c_str(),side,layers)){
        std::cerr<<"Failed to decode block atlas: "<<path<<'\n';return 0;
    }
    GLint limit=0;glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS,&limit);
    if(limit<AtlasActiveLayers)return 0;
    GLuint texture=0;glGenTextures(1,&texture);if(!texture)return 0;
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,texture);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,side,side,AtlasActiveLayers,0,GL_RGBA,GL_UNSIGNED_BYTE,layers.data());
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,0);
    return texture;
}

bool checkGlErrors(const char* stage) {
    bool clean = true;
    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError()) {
        std::cerr << "OpenGL error during " << stage << ": " << error << '\n';
        clean = false;
    }
    return clean;
}

bool uploadMesh(GpuChunkMesh& target, const ChunkMeshData& mesh) {
    static_assert(sizeof(MeshIndex) == sizeof(GLushort));
    static_assert(std::is_standard_layout_v<PackedVertex>);
    if (mesh.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())
        || mesh.vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(PackedVertex)
        || mesh.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(MeshIndex)) {
        std::cerr << "Chunk mesh exceeds OpenGL buffer/count limits" << '\n';
        return false;
    }
    if (!validBounds(mesh.localBounds)) {
        std::cerr << "Chunk mesh has invalid geometry bounds" << '\n';return false;
    }
    std::vector<PackedVertex> packed;
    packed.reserve(mesh.vertices.size());
    for (const auto& vertex : mesh.vertices) {
        PackedVertex point{};
        if (!packVertex(vertex, point)) {
            std::cerr << "Mesh vertex cannot be encoded as a block corner\n";
            return false;
        }
        packed.push_back(point);
    }
    glGenVertexArrays(1, &target.vao);
    glGenBuffers(1, &target.vbo);
    glGenBuffers(1, &target.ebo);
    if (target.vao == 0 || target.vbo == 0 || target.ebo == 0) {
        std::cerr << "Failed to create chunk mesh objects" << '\n';
        return false;
    }
    glBindVertexArray(target.vao);
    glBindBuffer(GL_ARRAY_BUFFER, target.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(PackedVertex)), packed.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, target.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(MeshIndex)), mesh.indices.data(), GL_STATIC_DRAW);
    glVertexAttribIPointer(0, 1, GL_UNSIGNED_INT, sizeof(PackedVertex), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (!checkGlErrors("chunk mesh upload")) return false;
    target.localBounds = mesh.localBounds;
    target.materials = mesh.materials;
    target.representedBlocks = mesh.representedBlocks;
    target.vertexCount = mesh.vertices.size();
    target.missingNeighborFaces = mesh.missingNeighborFaces;
    return true;
}

// Handles are owned by RendererState or by the temporary staging list
void releaseMesh(GpuChunkMesh& mesh) {
    releaseFluidMesh(mesh.fluid);
    glDeleteVertexArrays(1, &mesh.vao);
    glDeleteBuffers(1, &mesh.vbo);
    glDeleteBuffers(1, &mesh.ebo);
    mesh.vao = mesh.vbo = mesh.ebo = 0;
}

void placeMesh(GpuChunkMesh& mesh, const ChunkKey& key) {
    mesh.chunk = {key[0], key[1], key[2]};
    const auto position = worldToRenderPoint({
        static_cast<double>(static_cast<long long>(key[0]) * ChunkSize),
        static_cast<double>(static_cast<long long>(key[1]) * ChunkSize),
        static_cast<double>(static_cast<long long>(key[2]) * ChunkSize)});
    mesh.translation = {static_cast<float>(position[0]), static_cast<float>(position[1]), static_cast<float>(position[2])};
}

// A single reusable cube keeps progressive damage out of the terrain mesh.
bool initializeImpact(RendererState& r){
    constexpr auto vertex=R"(#version 330 core
uniform mat4 transform;
out vec2 uv;
flat out int side;
void main(){
    int face=gl_VertexID/4;
    side=face;
    int axis=face/2;
    float signSide=face%2==0?1.0:-1.0;
    vec2 corners[4]=vec2[4](vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,1));
    uv=corners[gl_VertexID%4];
    vec3 p;
    p[axis]=signSide*.5;
    p[(axis+1)%3]=(uv.x-.5)*signSide;
    p[(axis+2)%3]=uv.y-.5;
    gl_Position=transform*vec4(p,1);
})";
    constexpr auto fragment=R"(#version 330 core
in vec2 uv;
flat in int side;
uniform ivec3 tiles;
uniform sampler2DArray materials;
uniform sampler2D strip;
uniform int stage;
out vec4 color;
void main(){
    if(stage==0){
        int layer=side==2?tiles.y:side==3?tiles.z:tiles.x;
        vec2 coord=side<2?vec2(uv.y,side==0?uv.x:1.-uv.x):uv;
        color=texture(materials,vec3(coord,float(layer)));
        if(color.a<.5)discard;
        color.rgb*=side==2?1.0:side<2?.8:.66;
        return;
    }
    int n=textureSize(strip,0).y;
    ivec2 pixel=clamp(ivec2(uv*float(n)),ivec2(0),ivec2(n-1));
    color=texelFetch(strip,pixel+ivec2((stage-1)*n,0),0);
})";
    r.impactProgram=createShaderProgram(vertex,fragment);
    if(!r.impactProgram)return false;
    glUseProgram(r.impactProgram);
    glUniform1i(glGetUniformLocation(r.impactProgram,"materials"),1);
    glUseProgram(0);
    int w=0,h=0,c=0;
    const auto path=std::string("assets/textures/")+textureQualityName(r.textureQuality)+"/impact.png";
    stbi_set_flip_vertically_on_load(false);
    auto* pixels=stbi_load(path.c_str(),&w,&h,&c,4);
    if(!pixels||w!=8*h||h!=textureSize(r.textureQuality,AssetDensity::Environment)){
        stbi_image_free(pixels);
        std::cerr<<"Invalid impact strip: "<<path<<'\n';
        return false;
    }
    glGenTextures(1,&r.impactTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,r.impactTexture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    stbi_image_free(pixels);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D,0);
    std::array<unsigned char,36> indices{};
    constexpr unsigned char order[]{0,1,2,2,3,0};
    for(unsigned k=0;k<36;++k)indices[k]=4*(k/6)+order[k%6];
    glGenVertexArrays(1,&r.impactVao);
    glGenBuffers(1,&r.impactEbo);
    glBindVertexArray(r.impactVao);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,r.impactEbo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size(),indices.data(),GL_STATIC_DRAW);
    glBindVertexArray(0);
    return checkGlErrors("impact overlay");
}

// Reuse the indexed impact cube and approved atlas until item models are available.
void drawPickups(const RendererState& r,const glm::mat4& vp,RenderCounters& counters){
    if(r.pickups.empty())return;
    glUseProgram(r.impactProgram);
    glUniform1i(glGetUniformLocation(r.impactProgram,"stage"),0);
    const auto transform=glGetUniformLocation(r.impactProgram,"transform");
    const auto tiles=glGetUniformLocation(r.impactProgram,"tiles");
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D_ARRAY,r.blockAtlas);
    glBindVertexArray(r.impactVao);
    for(const auto& pickup:r.pickups){
        const auto p=worldToRenderPoint(pickup.position);
        const auto center=glm::vec3(p[0],p[1],p[2]);
        const auto clip=vp*glm::vec4(center,1.f);
        if(clip.w<-.3f||std::abs(clip.x)>clip.w+1.f||std::abs(clip.y)>clip.w+1.f)continue;
        const bool torch=isTorch(pickup.material);
        const auto block=torch?BlockType::OakLog:pickup.material;
        const auto scale=torch?glm::vec3(.1f,.28f,.1f):glm::vec3(.28f);
        const auto model=glm::scale(glm::translate(vp,center),scale);
        glUniformMatrix4fv(transform,1,GL_FALSE,glm::value_ptr(model));
        glUniform3i(tiles,blockFaceLayer(block,0),blockFaceLayer(torch?BlockType::Lava:block,2),blockFaceLayer(block,3));
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_BYTE,nullptr);
        recordIndexedDraw(counters,36);
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D_ARRAY,0);
    glActiveTexture(GL_TEXTURE0);
    glUseProgram(r.shaderProgram);
}

void drawImpact(const RendererState& r,const RaycastResult& hit,const glm::mat4& vp,RenderCounters& counters){
    if(!r.impactStage||r.impactStage>8||hit.status!=RaycastStatus::Hit||hit.startedInBlock)return;
    const auto p=worldToRenderPoint({double(hit.block.x),double(hit.block.y),double(hit.block.z)});
    const auto transform=glm::translate(vp,glm::vec3(p[0],p[1],p[2]));
    glUseProgram(r.impactProgram);
    glUniformMatrix4fv(glGetUniformLocation(r.impactProgram,"transform"),1,GL_FALSE,glm::value_ptr(transform));
    glUniform1i(glGetUniformLocation(r.impactProgram,"stage"),int(r.impactStage));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,r.impactTexture);
    glBindVertexArray(r.impactVao);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1,-1);
    glDepthMask(GL_FALSE);
    glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_BYTE,nullptr);
    recordIndexedDraw(counters,36);
    glDepthMask(GL_TRUE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D,0);
    glBindVertexArray(0);
}

bool initializeLinePass(RendererState& renderer) {
    const char* vertexSource = R"GLSL(#version 330 core
layout(location = 0) in vec3 position;
uniform mat4 transform;
uniform float depthBias;
void main() {
 gl_Position = transform * vec4(position, 1.0);
 gl_Position.z -= depthBias * gl_Position.w;
}
)GLSL";
    const std::string fragmentSource = std::string(R"GLSL(#version 330 core
uniform vec3 color;
out vec4 FragColor;
void main() { FragColor = vec4(color, 1.0); }
)GLSL");    renderer.lineProgram = createShaderProgram(vertexSource, fragmentSource.c_str());
    if (renderer.lineProgram == 0) return false;
    renderer.lineTransformLocation = glGetUniformLocation(renderer.lineProgram, "transform");
    renderer.lineColorLocation = glGetUniformLocation(renderer.lineProgram, "color");
    renderer.lineDepthBiasLocation = glGetUniformLocation(renderer.lineProgram, "depthBias");
    if (renderer.lineTransformLocation == -1 || renderer.lineColorLocation == -1 || renderer.lineDepthBiasLocation == -1) return false;

    // Twelve cube edges, then two unit crosshair segments; positions only
    const float vertices[] = {
        -.5f,-.5f,-.5f,  .5f,-.5f,-.5f,  .5f,-.5f,-.5f,  .5f,.5f,-.5f,
        .5f,.5f,-.5f,  -.5f,.5f,-.5f,  -.5f,.5f,-.5f,  -.5f,-.5f,-.5f,
        -.5f,-.5f,.5f,  .5f,-.5f,.5f,  .5f,-.5f,.5f,  .5f,.5f,.5f,
        .5f,.5f,.5f,  -.5f,.5f,.5f,  -.5f,.5f,.5f,  -.5f,-.5f,.5f,
        -.5f,-.5f,-.5f,  -.5f,-.5f,.5f,  .5f,-.5f,-.5f,  .5f,-.5f,.5f,
        .5f,.5f,-.5f,  .5f,.5f,.5f,  -.5f,.5f,-.5f,  -.5f,.5f,.5f,
        -1,0,0,  1,0,0,  0,-1,0,  0,1,0
    };
    glGenVertexArrays(1, &renderer.lineVao);
    glGenBuffers(1, &renderer.lineVbo);
    if (renderer.lineVao == 0 || renderer.lineVbo == 0) return false;
    glBindVertexArray(renderer.lineVao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer.lineVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    return checkGlErrors("selection line setup");
}

void drawSelectionLines(const RendererState& renderer, const RaycastResult& selection, const glm::mat4& viewProjection,
                        int width, int height, RenderCounters& counters) {
    glUseProgram(renderer.lineProgram);
    glBindVertexArray(renderer.lineVao);
    glLineWidth(1.0f);
    glDepthMask(GL_FALSE);
    if (selection.status == RaycastStatus::Hit && !selection.startedInBlock) {
        const auto center = worldToRenderPoint({static_cast<double>(selection.block.x),
            static_cast<double>(selection.block.y), static_cast<double>(selection.block.z)});
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center[0], center[1], center[2]));
        if(isTorch(selection.type)){
            const auto box=torchBox(selection.type);
            const glm::vec3 offset((box.min[0]+box.max[0])/2,(box.min[1]+box.max[1])/2,(box.min[2]+box.max[2])/2);
            model=glm::translate(model,offset);
            model=glm::scale(model,glm::vec3(box.max[0]-box.min[0],box.max[1]-box.min[1],box.max[2]-box.min[2]));
        }
        const glm::mat4 transform = viewProjection * model;
        glDepthFunc(GL_LEQUAL);
        glUniform1f(renderer.lineDepthBiasLocation, 0.00001f);
        glUniformMatrix4fv(renderer.lineTransformLocation, 1, GL_FALSE, glm::value_ptr(transform));
        glUniform3f(renderer.lineColorLocation, 1.0f, 0.85f, 0.2f);
        glDrawArrays(GL_LINES, 0, 24);
        recordLineDraw(counters, 24);
    }
    glUniform1f(renderer.lineDepthBiasLocation, 0.0f);
    // Pixel-sized crosshair in clip space, independent of world depth and FOV
    glDisable(GL_DEPTH_TEST);
    const glm::mat4 crosshair = glm::scale(glm::mat4(1.0f),
        glm::vec3(2.0f * renderer.crosshairHalfSizePixels / width, 2.0f * renderer.crosshairHalfSizePixels / height, 1.0f));
    glUniformMatrix4fv(renderer.lineTransformLocation, 1, GL_FALSE, glm::value_ptr(crosshair));
    glUniform3f(renderer.lineColorLocation, 1.0f, 1.0f, 1.0f);
    glDrawArrays(GL_LINES, 24, 4);
    recordLineDraw(counters, 4);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glBindVertexArray(0);
    glUseProgram(0);
}

} // namespace


namespace {
bool initializeSky(RendererState& r) {
    const char* vs=R"GLSL(#version 330 core
out vec2 screenUv;
void main(){
 vec2 p=vec2((gl_VertexID==1)?3.0:-1.0,(gl_VertexID==2)?3.0:-1.0);
 screenUv=p*0.5+0.5;gl_Position=vec4(p,0,1);
}
)GLSL";
    const char* fs=R"GLSL(#version 330 core
in vec2 screenUv;
uniform mat4 inverseClip;
uniform vec3 eye,sun,zenith,horizon;
uniform vec2 weather;
float cloudHash(vec2 cell){
 uvec2 v=uvec2(ivec2(cell));
 uint h=v.x*73856093u^v.y*19349663u;
 h^=h>>13u;h*=0x85ebca6bu;h^=h>>16u;
 return float(h&255u)/255.;
}
float cloudNoise(vec2 p){
 vec2 i=floor(p),f=smoothstep(vec2(0),vec2(1),fract(p));
 return mix(mix(cloudHash(i),cloudHash(i+vec2(1,0)),f.x),
            mix(cloudHash(i+vec2(0,1)),cloudHash(i+vec2(1)),f.x),f.y);
}
out vec4 FragColor;
void main(){
 vec4 farPoint=inverseClip*vec4(screenUv*2.0-1.0,1,1);
 vec3 ray=normalize(farPoint.xyz/farPoint.w-eye);
 vec3 color=mix(horizon,zenith,pow(clamp(ray.y,0.0,1.0),0.6));
 float daylight=smoothstep(-0.12,0.08,sun.y);
 float dusk=exp(-abs(sun.y)*10.0)*exp(-abs(ray.y)*6.0);
 color+=vec3(0.20,0.07,0.01)*dusk;
 color+=vec3(1.0,0.79,0.42)*smoothstep(0.9990,0.9997,dot(ray,sun))*daylight;
 color+=vec3(0.42,0.49,0.64)*smoothstep(0.9992,0.99975,dot(ray,-sun))*(1.0-daylight);

 if(weather.x>=0. && ray.y>.035){
  vec2 plane=(eye.xz+ray.xz*max(32.,320.-eye.y)/ray.y)/150.;
  plane+=vec2(cos(weather.y),sin(weather.y))*6.;
  float field=.74*cloudNoise(plane)+.26*cloudNoise(plane*3.7);
  float cover=smoothstep(.72,.86,field+weather.x*.18)*smoothstep(.035,.22,ray.y);
  vec3 mist=mix(horizon,vec3(.98,.95,.90),daylight*.65);
  color=mix(color,mist,cover*.76);
 }
 // A cube-projected integer cell field avoids precision loss at sparse star thresholds.
 vec3 axis=abs(ray);
 vec2 starPlane;
 uint face;
 if(axis.y>=axis.x && axis.y>=axis.z){starPlane=ray.xz/axis.y;face=1u;}
 else if(axis.x>=axis.z){starPlane=ray.yz/axis.x;face=2u;}
 else {starPlane=ray.xy/axis.z;face=3u;}
 vec2 grid=starPlane*160.0;
 uvec2 cell=uvec2(ivec2(floor(grid)));
 uint hash=cell.x*73856093u ^ cell.y*19349663u ^ face*83492791u;
 hash^=hash>>13u;hash*=0x85ebca6bu;hash^=hash>>16u;
 float starShape=1.0-smoothstep(0.05,0.27,length(fract(grid)-vec2(0.5)));
 float stars=((hash&1023u)<6u)?starShape:0.0;

 color+=vec3(0.6,0.63,0.7)*stars*(1.0-daylight)*smoothstep(0.0,0.2,ray.y);
 FragColor=vec4(color,1);
}
)GLSL";
    r.skyProgram=createShaderProgram(vs,fs);
    if(!r.skyProgram)return false;
    glGenVertexArrays(1,&r.skyVao);
    r.skyInverse=glGetUniformLocation(r.skyProgram,"inverseClip");
    r.skyEye=glGetUniformLocation(r.skyProgram,"eye");
    r.skySun=glGetUniformLocation(r.skyProgram,"sun");
    r.skyTop=glGetUniformLocation(r.skyProgram,"zenith");
    r.skyHorizon=glGetUniformLocation(r.skyProgram,"horizon");
    return r.skyVao && r.skyInverse>=0 && r.skyEye>=0 && r.skySun>=0 && r.skyTop>=0 && r.skyHorizon>=0;
}
void drawSky(const RendererState& r,const glm::mat4& clip,const CameraState& camera) {
    auto sun=sampleSun(r.environment.clock.phase);
    auto top=skyZenith(sun.daylight),horizon=skyHorizon(sun.daylight);
    auto inverse=glm::inverse(clip);
    glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);
    glUseProgram(r.skyProgram);
    glUniform2f(glGetUniformLocation(r.skyProgram,"weather"),r.environment.clouds?r.environment.humidity:-1.f,float(r.environment.clock.phase*6.2831853));
    glUniformMatrix4fv(r.skyInverse,1,GL_FALSE,glm::value_ptr(inverse));
    glUniform3fv(r.skyEye,1,glm::value_ptr(camera.position));
    glUniform3fv(r.skySun,1,sun.direction.data());
    glUniform3fv(r.skyTop,1,top.data());glUniform3fv(r.skyHorizon,1,horizon.data());
    glBindVertexArray(r.skyVao);glDrawArrays(GL_TRIANGLES,0,3);glBindVertexArray(0);
    glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
}
}

bool uploadChunkMesh(GpuChunkMesh& target,const ChunkMeshData& data,const ChunkKey& key) {
    placeMesh(target,key);return uploadMesh(target,data);
}
void releaseChunkMesh(GpuChunkMesh& mesh){releaseMesh(mesh);}

bool initializeRenderer(RendererState& renderer, World& world) {
    try {
        if(!textureQualityAvailable(renderer.textureQuality)) {
            std::cerr<<"Unsupported texture quality\n";return false;
        }
        if (!checkGlErrors("before renderer setup")) return false;
        // Shader sources
        const char* vertexSource = R"GLSL(#version 330 core
    layout(location = 0) in uint corner;
    layout(location = 1) in vec3 distantPosition;
    layout(location = 2) in vec2 distantUv;
    layout(location = 3) in uint distantFlags;
    layout(location=4) in vec3 instancePosition;
    uniform bool distantMesh,featureMesh,instancedMesh,waterEffectMesh;
    uniform vec3 billboardRight;
    out vec2 uv;
    flat out vec3 faceNormal;
    out vec3 worldPosition;
    flat out vec3 plantLightPoint;
    flat out uint material;
    flat out float vertexSky;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main() {
        vec3 position = (distantMesh||featureMesh) ? distantPosition : vec3(float(corner&31u),float((corner>>5u)&31u),float((corner>>10u)&31u))-vec3(0.5);
        if(waterEffectMesh&&(distantFlags>>3u)==25u)position=position.x*billboardRight+vec3(0,position.y,0);
        if(instancedMesh)position+=instancePosition;
        gl_Position = projection * view * model * vec4(position, 1.0);
        uv = (distantMesh||featureMesh) ? distantUv : vec2(float((corner>>15u)&1u),float((corner>>16u)&1u));
        vertexSky=(distantMesh&&(distantFlags&(1u<<15))!=0u)?float((distantFlags>>11)&15u)/15.:-1.;
        material = (distantMesh||featureMesh) ? (distantFlags >> 3u)&255u : (corner>>20u)&255u;
        const vec3 normals[6]=vec3[6](vec3(1,0,0),vec3(-1,0,0),vec3(0,1,0),vec3(0,-1,0),vec3(0,0,1),vec3(0,0,-1));
        faceNormal=normals[int((distantMesh||featureMesh) ? distantFlags&7u : (corner>>17u)&7u)];
        worldPosition=vec3(model*vec4(position,1.0));
        if(material==8u){
            vec3 p=worldPosition+vec3(.5);
            uv=abs(faceNormal.y)>.5?p.xz:abs(faceNormal.x)>.5?p.zy:p.xy;
            // Offset successive planes without opening seams across merged quads.
            float plane=dot(floor(p+.001),abs(faceNormal));
            uv+=fract(plane*vec2(.375,.625));
        }
        plantLightPoint=vec3(model*vec4(instancePosition+vec3(0,.03,0),1.0));
    }
    )GLSL";

        const std::string fragmentSource = std::string(R"GLSL(#version 330 core
    in vec2 uv;
    flat in vec3 faceNormal;
    in vec3 worldPosition;
    flat in vec3 plantLightPoint;
    uniform bool lightingEnabled,fogEnabled,distantMesh,horizonFog,fluidMesh,waterEffectMesh;
    uniform ivec2 waterEffectFrames;
    uniform int vegetationPass;
    uniform ivec4 liquidFrames;
    uniform vec3 detailedMin,detailedMax;
    uniform bool featureMesh;
    uniform int diagnosticPass;
    uniform bool debugMaterialOutput,debugLightOutput,exteriorHeightfield;
    uniform vec3 fogColor,cameraEye;
    uniform vec2 fogRange,readinessFogRange;
    uniform vec4 sectorEnd;
    uniform bool contact;
    float readinessMask(vec2 delta){
        float d=length(delta);
        if(sectorEnd.x<=0.)return smoothstep(readinessFogRange.x,readinessFogRange.y,d);
        float x=delta.x>=0.?sectorEnd.x:sectorEnd.y;
        float z=delta.y>=0.?sectorEnd.z:sectorEnd.w;
        // Feather inward at diagonals without passing either missing edge.
        float axis=abs(delta.x)-abs(delta.y);
        float end=mix(min(x,z),axis>0.?x:z,smoothstep(0.,max(1.,.11*d),abs(axis)));
        return smoothstep(max(0.,end-16.),end,d);
    }
    uniform vec3 sunDirection,ambientLight,sunColor;
    uniform float caveVisibility;
    flat in uint material;
    flat in float vertexSky;
    uniform sampler2DArray blockAtlas;
    uniform sampler3D voxelLight,previousVoxelLight;
    uniform vec3 previousLightMinimum;
    uniform float skyTransition;
    uniform sampler2D skyRoofs;
    uniform bool occlusionEnabled;
    uniform vec3 lightMinimum;
    uniform vec2 roofMinimum;
)GLSL")+VoxelLightFunctions+R"GLSL(
    out vec4 FragColor;

    void main() {
        vec3 ownerPoint = worldPosition - faceNormal * 0.002;
        if(distantMesh && all(greaterThan(ownerPoint,detailedMin)) && all(lessThan(ownerPoint,detailedMax)))discard;
        if(diagnosticPass==1){
            FragColor=vec4(float(material+1u)/255.,distantMesh?1.:.25,featureMesh?1.:0.,1.);
            return;
        }
        if(diagnosticPass==2){
            vec3 p=worldPosition+faceNormal*.03;
            float sky=worldLight(p).r;
            FragColor=vec4(directSky(p),sky,max(vertexSky,0.),1.);
            return;
        }
        if(diagnosticPass==3){
            float xz=length(worldPosition.xz-cameraEye.xz);
            float a=smoothstep(fogRange.x,fogRange.y,horizonFog?xz:length(worldPosition-cameraEye));
            float b=horizonFog?readinessMask(worldPosition.xz-cameraEye.xz):0.;
            FragColor=vec4(a,b,vertexSky>=0.?1.:0.,1.);
            return;
        }
        if(debugLightOutput){FragColor=vec4(worldLight(vegetationPass>0?plantLightPoint:worldPosition+faceNormal*.03).rgb,1);return;}
        if(debugMaterialOutput){FragColor=vec4((float(material)+1.0)/255.0,0,0,1);return;}
        if(vegetationPass>0) {
            float distanceXZ=length(worldPosition.xz-cameraEye.xz);
            const int pattern[16]=int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
            ivec2 pixel=ivec2(gl_FragCoord.xy)&ivec2(3);
            float threshold=(float(pattern[pixel.y*4+pixel.x])+.5)/16.0;
            if(1.0-smoothstep(80.0,96.0,distanceXZ)<=threshold)discard;
            float farWeight=smoothstep(24.0,32.0,distanceXZ);
            if(vegetationPass==2&&threshold>=farWeight)discard;
            if(vegetationPass==3&&threshold<farWeight)discard;
        }
        // Exact tiles have culling disabled for caves. Through a leaf hole,
        // the rear shell must not appear only while the exact tile owns it.
        if(material==8u&&!gl_FrontFacing)discard;
        uint layer=material;
        if(material==14u)layer=uint(abs(faceNormal.y)>.5?liquidFrames.x:liquidFrames.z);
        if(material==15u)layer=uint(abs(faceNormal.y)>.5?liquidFrames.y:liquidFrames.w);
        if(material==25u)layer=uint(waterEffectFrames.x);
        if(material==26u)layer=uint(waterEffectFrames.y);
        vec4 base = texture(blockAtlas, vec3(uv,float(layer)));
        if(fluidMesh&&material==14u)base.a=.72;
        if(base.a<(waterEffectMesh?.01:.5))discard;
        if(lightingEnabled&&material!=15u) {
            vec3 normal=distantMesh&&!gl_FrontFacing?-faceNormal:faceNormal;
            float diffuse=max(dot(normal,sunDirection),0.0);
            float daylight=smoothstep(-0.12,0.08,sunDirection.y);
            vec3 linear=mix(base.rgb/12.92,pow((base.rgb+0.055)/1.055,vec3(2.4)),step(vec3(0.04045),base.rgb));
            vec3 illumination=ambientLight+sunColor*diffuse*daylight;
            if(occlusionEnabled){
                vec4 light=worldLight(vegetationPass>0?plantLightPoint:worldPosition+normal*.03);
                if(vertexSky>=0)light.r=max(light.r,vertexSky);
                illumination=voxelIllumination(light,normal,worldPosition,illumination);
                if(contact && vegetationPass==0){
                    vec3 q=worldPosition+normal*.51-lightMinimum;
                    float margin=min(min(q.x,q.y),min(q.z,min(32.-q.x,min(32.-q.y,32.-q.z))));
                    if(margin>1.){
                        vec3 edge=fract(q+.5)-.5;
                        float occ=0.;
                        for(int axis=0;axis<3;++axis)if(abs(normal[axis])<.5){
                            ivec3 adjacent=ivec3(floor(q+.5));
                            adjacent[axis]+=edge[axis]<0.?-1:1;
                            if(texelFetch(voxelLight,adjacent,0).r*255.>15.5)
                                occ+=smoothstep(.14,.5,abs(edge[axis]));
                        }
                        illumination*=1.-.12*occ*smoothstep(1.,4.,margin);
                    }
                }
            }
            linear*=illumination;
            // Keep the host rock dark. Only rare crystal pixels have a soft sheen.
            if(material>=74u&&material<=76u){
                float crystal=max(base.g,base.b)-min(base.r,base.g);
                linear+=base.rgb*base.rgb*.012*smoothstep(.06,.19,crystal);
            }
            base.rgb=mix(linear*12.92,1.055*pow(max(linear,vec3(0)),vec3(1.0/2.4))-0.055,step(vec3(0.0031308),linear));
        }
        if(fogEnabled) {
            float atmosphere=smoothstep(fogRange.x,fogRange.y,(horizonFog?length(worldPosition.xz-cameraEye.xz):length(worldPosition-cameraEye)));
            float readiness=horizonFog?readinessMask(worldPosition.xz-cameraEye.xz):0.0;
            base.rgb=mix(base.rgb,fogColor,max(atmosphere,readiness));
        }
        FragColor = base;
    }
    )GLSL";

        // Program and uniform locations
        renderer.shaderProgram = createShaderProgram(vertexSource, fragmentSource.c_str());
        if (renderer.shaderProgram == 0) {
            return false;
        }
        renderer.modelLocation = glGetUniformLocation(renderer.shaderProgram, "model");
        renderer.viewLocation = glGetUniformLocation(renderer.shaderProgram, "view");
        renderer.projectionLocation = glGetUniformLocation(renderer.shaderProgram, "projection");
        if (renderer.modelLocation == -1 || renderer.viewLocation == -1 || renderer.projectionLocation == -1) {
            std::cerr << "Transform uniform was not found" << '\n';
            shutdownRenderer(renderer);
            return false;
        }

        renderer.debugMaterialLocation=glGetUniformLocation(renderer.shaderProgram,"debugMaterialOutput");
        renderer.horizonFogLocation=glGetUniformLocation(renderer.shaderProgram,"horizonFog");
        renderer.waterEffectLocation=glGetUniformLocation(renderer.shaderProgram,"waterEffectMesh");
        renderer.waterEffectFramesLocation=glGetUniformLocation(renderer.shaderProgram,"waterEffectFrames");
        renderer.billboardLocation=glGetUniformLocation(renderer.shaderProgram,"billboardRight");
        renderer.fluidLocation=glGetUniformLocation(renderer.shaderProgram,"fluidMesh");
        renderer.liquidFramesLocation=glGetUniformLocation(renderer.shaderProgram,"liquidFrames");
        renderer.featureLodLocation=glGetUniformLocation(renderer.shaderProgram,"vegetationPass");
        renderer.featureLocation=glGetUniformLocation(renderer.shaderProgram,"featureMesh");
        renderer.instancedLocation=glGetUniformLocation(renderer.shaderProgram,"instancedMesh");
        renderer.distantLocation=glGetUniformLocation(renderer.shaderProgram,"distantMesh");
        renderer.exteriorLocation=glGetUniformLocation(renderer.shaderProgram,"exteriorHeightfield");
        renderer.detailMinLocation=glGetUniformLocation(renderer.shaderProgram,"detailedMin");
        renderer.detailMaxLocation=glGetUniformLocation(renderer.shaderProgram,"detailedMax");
        renderer.fogLocation=glGetUniformLocation(renderer.shaderProgram,"fogEnabled");
        renderer.fogColorLocation=glGetUniformLocation(renderer.shaderProgram,"fogColor");
        renderer.fogRangeLocation=glGetUniformLocation(renderer.shaderProgram,"fogRange");
        renderer.sectorLocation=glGetUniformLocation(renderer.shaderProgram,"sectorEnd");
        renderer.readinessFogRangeLocation=glGetUniformLocation(renderer.shaderProgram,"readinessFogRange");
        renderer.eyeLocation=glGetUniformLocation(renderer.shaderProgram,"cameraEye");
        renderer.lightingLocation=glGetUniformLocation(renderer.shaderProgram,"lightingEnabled");
        renderer.sunLocation=glGetUniformLocation(renderer.shaderProgram,"sunDirection");
        renderer.ambientLocation=glGetUniformLocation(renderer.shaderProgram,"ambientLight");
        renderer.sunColorLocation=glGetUniformLocation(renderer.shaderProgram,"sunColor");
        if(renderer.lightingLocation<0 || renderer.sunLocation<0 || renderer.ambientLocation<0 || renderer.sunColorLocation<0)return false;
        renderer.blockAtlas=loadBlockAtlas(renderer.textureQuality);
        if(!renderer.blockAtlas){shutdownRenderer(renderer);return false;}
        const auto sampler=glGetUniformLocation(renderer.shaderProgram,"blockAtlas");
        if(sampler<0){shutdownRenderer(renderer);return false;}
        glUseProgram(renderer.shaderProgram);glUniform1i(sampler,0);glUseProgram(0);
        if (!checkGlErrors("shader and texture setup")) {
            shutdownRenderer(renderer);
            return false;
        }
        if(!initializeSky(renderer)){shutdownRenderer(renderer);return false;}
        if (!initializeLinePass(renderer)||!initializeImpact(renderer)) {
            shutdownRenderer(renderer);
            return false;
        }
        markAllChunksChanged(world);
        MeshUpdateStats initialUpdates;
        if (!synchronizeMeshes(renderer, world, initialUpdates)) {
            shutdownRenderer(renderer);
            return false;
        }
        std::size_t vertices = 0, indices = 0, provisional = 0, represented = 0;
        for (const GpuChunkMesh& mesh : renderer.meshes) {
            vertices += mesh.vertexCount;
            for (const IndexRange& range : mesh.materials) indices += range.indexCount;
            provisional += mesh.missingNeighborFaces;
            represented += mesh.representedBlocks;
        }
        // Full opaque cubes use outward counterclockwise triangles
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glClearDepth(1.0);
        glClearColor(0.10f, 0.20f, 0.35f, 1.0f);
        if (!checkGlErrors("renderer setup")) {
            shutdownRenderer(renderer);
            return false;
        }
        std::cout << "Chunk meshes: " << renderer.meshes.size() << "; vertices: " << vertices
            << "; indices: " << indices << "; faces: " << indices / 6
            << "; provisional faces: " << provisional << "; represented blocks: " << represented << '\n';
        return true;
    } catch (const std::bad_alloc&) {
        std::cerr << "CPU allocation failed while preparing chunk meshes" << '\n';
        shutdownRenderer(renderer);
        return false;
    }
}

MeshBatch::~MeshBatch() {
    clear();
}

void MeshBatch::clear() noexcept {
    for (auto& mesh : pending) releaseMesh(mesh);
    pending.clear();
    keys.clear();
    cursor = 0;
    stats = {};
}

MeshProgress prepareMeshes(RendererState& renderer, const World& world, MeshBatch& batch,
                           std::size_t maxChunks, std::size_t maxKeys, LoadingTimings* timings) {
    if (!maxChunks || !maxKeys || renderer.shaderProgram == 0 || !checkGlErrors("before mesh synchronization"))
        return MeshProgress::Failed;
    try {
        if (batch.keys.empty()) {
            const auto& keys = world.changes.chunks;
            batch.keys.assign(keys.begin(), keys.end());
            batch.stats.queuedChunks = keys.size();
            batch.pending.reserve(keys.size());
            renderer.meshes.reserve(renderer.meshes.size() + keys.size());
        }
        renderer.meshes.reserve(renderer.meshes.size()+batch.keys.size());
        std::size_t rebuilt = 0;
        const auto first = batch.cursor;
        while (batch.cursor < batch.keys.size() && batch.cursor - first < maxKeys && rebuilt < maxChunks) {
            const auto& key = batch.keys[batch.cursor++];
            if (timings) ++timings->visitedKeys;
            const ChunkMeshData mesh = [&] {
                ScopedHostTime timer(timings?&timings->meshBuild:nullptr);
                return buildChunkMesh(world, {key[0],key[1],key[2]});
            }();
            if (mesh.status == SurfaceStatus::RegionMissing) continue;
            if (mesh.status != SurfaceStatus::Ready) return MeshProgress::Failed;
            // Empty chunks still consume a key and retire any previous GPU mesh at commit.
            if (mesh.opaqueBlocks == 0) {
                if (timings) ++timings->airChunks;
                continue;
            }
            ++rebuilt;
            if(timings) ++timings->rebuilt;
            ++batch.stats.rebuiltChunks;
            if (mesh.indices.empty()) continue;
            batch.pending.emplace_back();
            placeMesh(batch.pending.back(), key);
            {
                ScopedHostTime timer(timings?&timings->upload:nullptr);
                if (!uploadMesh(batch.pending.back(), mesh)) return MeshProgress::Failed;
            }
            if(timings) {
                ++timings->uploaded;
                timings->uploadBytes+=mesh.vertices.size()*sizeof(PackedVertex)+mesh.indices.size()*sizeof(MeshIndex);
            }
            ++batch.stats.uploadedMeshes;
        }
        return batch.cursor == batch.keys.size() ? MeshProgress::Ready : MeshProgress::Pending;
    } catch (const std::bad_alloc&) {
        std::cerr << "CPU allocation failed while staging changed chunk meshes" << '\n';
        return MeshProgress::Failed;
    }
}

bool invalidatePreparedMeshes(MeshBatch& batch,const WorldChanges& delta) {
    if(batch.keys.empty())return true;
    try {
        auto keys=batch.keys;
        for(const auto& key:delta.chunks)
            if(std::find(keys.begin()+static_cast<std::ptrdiff_t>(batch.cursor),keys.end(),key)==keys.end())keys.push_back(key);
        for(auto it=batch.pending.begin();it!=batch.pending.end();) {
            if(delta.chunks.contains({it->chunk.x,it->chunk.y,it->chunk.z})){releaseMesh(*it);it=batch.pending.erase(it);}else ++it;
        }
        batch.keys.swap(keys);batch.stats.queuedChunks=batch.keys.size();return true;
    }catch(const std::bad_alloc&){return false;}
}

MeshUpdateStats commitMeshes(RendererState& renderer, World& world, MeshBatch& batch) noexcept {
    auto committed = batch.stats;
    auto& pending = batch.pending;
    // No allocations remain: retire affected handles, transfer ownership, then acknowledge
    static_assert(std::is_nothrow_move_constructible_v<GpuChunkMesh>
        && std::is_nothrow_move_assignable_v<GpuChunkMesh>
        && std::is_nothrow_copy_constructible_v<GpuChunkMesh>, "Mesh commit must not throw");
    glBindVertexArray(0);
    auto current = renderer.meshes.begin();
    while (current != renderer.meshes.end()) {
        const ChunkKey key = {current->chunk.x, current->chunk.y, current->chunk.z};
        if (world.changes.chunks.contains(key)) {
            releaseMesh(*current);
            current = renderer.meshes.erase(current);
            ++committed.removedMeshes;
        } else {
            ++current;
        }
    }
    for (const GpuChunkMesh& mesh : pending) renderer.meshes.push_back(mesh);
    pending.clear(); // Ownership has transferred; passive records do not delete GL objects
    world.changes.chunks.clear();
    batch.clear();
    return committed;
}

// Local edits, initial upload, reset and development fixtures keep immediate synchronization.
bool synchronizeMeshes(RendererState& renderer, World& world, MeshUpdateStats& stats) {
    stats = {};
    const auto count = world.changes.chunks.size();
    if (!count) return true;
    MeshBatch batch;
    if (prepareMeshes(renderer, world, batch, count, count) != MeshProgress::Ready) return false;
    stats = commitMeshes(renderer, world, batch);
    return true;
}

bool updateChunkBorders(RendererState& r,GridPosition center){
 if(r.bordersReady&&samePosition(r.borderCenter,center))return true;
 auto chunks=makeChunkBorderLines(center,16),regions=makeChunkBorderLines(center,32);
 if(!r.borderVao){glGenVertexArrays(1,&r.borderVao);glGenBuffers(1,&r.borderVbo);}
 if(!r.borderVao||!r.borderVbo)return false;
 r.borderChunkVertices=GLsizei(chunks.size());r.borderRegionVertices=GLsizei(regions.size());chunks.insert(chunks.end(),regions.begin(),regions.end());
 glBindVertexArray(r.borderVao);glBindBuffer(GL_ARRAY_BUFFER,r.borderVbo);glBufferData(GL_ARRAY_BUFFER,chunks.size()*sizeof(chunks[0]),chunks.data(),GL_STATIC_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(chunks[0]),nullptr);glEnableVertexAttribArray(0);glBindVertexArray(0);
 r.borderCenter=center;r.bordersReady=glGetError()==GL_NO_ERROR;return r.bordersReady;
}

// Draw cached buffers; edits are synchronized before this function
RenderCounters drawFrame(const RendererState& renderer, const CameraState& camera, const RaycastResult& selection, int frameBufferWidth, int frameBufferHeight) {
    RenderCounters counters;
    if (frameBufferWidth <= 0 || frameBufferHeight <= 0 || renderer.shaderProgram == 0) return counters;
    const glm::vec3 forward = cameraForward(camera);
    const glm::mat4 view = glm::lookAtRH(camera.position, camera.position + forward, camera.worldUp);
    const float aspect = static_cast<float>(frameBufferWidth) / static_cast<float>(frameBufferHeight);
    const glm::mat4 projection = glm::perspectiveRH_NO(glm::radians(renderer.verticalFovDegrees), aspect, renderer.nearPlane, renderer.farPlane);
    // Extract once per frame from the same float projection/view used for drawing
    ClipMatrix clipMatrix{};
    if (renderer.frustumCullingEnabled) {
        const glm::mat4 clip = projection * view;
        for (int column = 0; column < 4; ++column)
            for (int row = 0; row < 4; ++row) clipMatrix[column * 4 + row] = clip[column][row];
    }
    const Frustum frustum = renderer.frustumCullingEnabled ? extractFrustum(clipMatrix) : Frustum{};
    glViewport(0, 0, frameBufferWidth, frameBufferHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if(renderer.environment.effectsEnabled && renderer.environment.skyEnabled){
        if(!renderer.submerged)drawSky(renderer,projection*view,camera);
        ++counters.drawCalls;++counters.nonIndexedTriangles;
    }
    glUseProgram(renderer.shaderProgram);
    glUniform1i(renderer.debugMaterialLocation,renderer.debugMaterialOutput);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"diagnosticPass"),renderer.diagnosticPass);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"occlusionEnabled"),renderer.occlusionReady);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"voxelLight"),2);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"skyRoofs"),3);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"previousVoxelLight"),4);
    glUniform1f(glGetUniformLocation(renderer.shaderProgram,"skyTransition"),renderer.skyTransition);
    if(renderer.occlusionReady){
        glUniform3fv(glGetUniformLocation(renderer.shaderProgram,"lightMinimum"),1,renderer.localLightMinimum.data());
        glUniform2fv(glGetUniformLocation(renderer.shaderProgram,"roofMinimum"),1,renderer.skyRoofMinimum.data());
        glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,renderer.localLightTexture);
        glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,renderer.skyRoofTexture);
        glUniform3fv(glGetUniformLocation(renderer.shaderProgram,"previousLightMinimum"),1,renderer.previousLightMinimum.data());
        glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_3D,renderer.previousLightTexture);
    }
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"staticLightPages"),5);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"staticLightIndex"),6);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"staticLightReady"),renderer.staticLightReady);
    glUniform3fv(glGetUniformLocation(renderer.shaderProgram,"staticLightMinimum"),1,renderer.staticLightMinimum.data());
    glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D_ARRAY,renderer.staticLightPages);
    glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_3D,renderer.staticLightIndex);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"cachedSkyPages"),7);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"cachedSkyIndex"),8);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"cachedSkyReady"),renderer.cachedSkyReady);
    glUniform3fv(glGetUniformLocation(renderer.shaderProgram,"cachedSkyMinimum"),1,renderer.cachedSkyMinimum.data());
    glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,renderer.cachedSkyPages);
    glActiveTexture(GL_TEXTURE8);glBindTexture(GL_TEXTURE_3D,renderer.cachedSkyIndex);
    setFluidAnimations(renderer);
    glUniform1i(renderer.exteriorLocation,GL_FALSE);glUniform1i(renderer.distantLocation,GL_FALSE);
    const auto sun=sampleCelestialLighting(renderer.environment.clock.phase);
    auto fog=horizonFogBands(renderer.environment,renderer.horizonEnabled,
        renderer.horizonEnabled&&(renderer.horizon.exactVoxels?renderer.cameraUnderground:renderer.horizon.volumeMode),renderer.horizonCoverage.requested,renderer.horizonFogEnd,renderer.horizon.exactVoxels);
    if(renderer.submerged){fog.enabled=true;fog.readinessEnabled=false;fog.atmosphere={1.5f,28.f};fog.color={.045f,.22f,.28f};glClearColor(fog.color[0],fog.color[1],fog.color[2],1);glClear(GL_COLOR_BUFFER_BIT);}
    glUniform1i(renderer.fogLocation,fog.enabled);
    glUniform1i(glGetUniformLocation(renderer.shaderProgram,"contact"),renderer.environment.contact);
    glUniform1i(renderer.horizonFogLocation,fog.readinessEnabled);
    glUniform3fv(renderer.fogColorLocation,1,fog.color.data());
    glUniform2fv(renderer.fogRangeLocation,1,fog.atmosphere.data());
    const std::array<float,4> global{};
    glUniform4fv(renderer.sectorLocation,1,renderer.horizon.exactVoxels?renderer.flight.visible.data():global.data());
    glUniform2fv(renderer.readinessFogRangeLocation,1,fog.readiness.data());
    glUniform3fv(renderer.eyeLocation,1,glm::value_ptr(camera.position));
    glUniform1i(renderer.lightingLocation,renderer.environment.effectsEnabled && renderer.environment.lightingEnabled);
    glUniform3fv(renderer.sunLocation,1,sun.direction.data());
    glUniform3fv(renderer.ambientLocation,1,sun.ambient.data());
    glUniform3fv(renderer.sunColorLocation,1,sun.color.data());
    glUniform1f(glGetUniformLocation(renderer.shaderProgram,"caveVisibility"),std::clamp(renderer.environment.caveVisibility,0.f,.12f));
    glUniformMatrix4fv(renderer.viewLocation, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(renderer.projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY,renderer.blockAtlas);
    // Preserve geometric depth; only selection lines receive a small clip-space bias.
    glDisable(GL_POLYGON_OFFSET_FILL);
    const auto submitMesh=[&](const GpuChunkMesh& mesh) {
        ++counters.meshesConsidered;
        Bounds3 renderedBounds;
        if (renderer.frustumCullingEnabled
            && translateBounds(mesh.localBounds, {mesh.translation[0], mesh.translation[1], mesh.translation[2]}, renderedBounds)
            && !mayIntersectFrustum(frustum, renderedBounds)) {
            ++counters.meshesCulled;
            return;
        }
        ++counters.meshesSubmitted;
        const glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(mesh.translation[0], mesh.translation[1], mesh.translation[2]));
        glUniformMatrix4fv(renderer.modelLocation, 1, GL_FALSE, glm::value_ptr(model));
        glBindVertexArray(mesh.vao);
        counters.blocksSubmitted += mesh.representedBlocks;
        std::size_t count=0;
        for(const auto& range:mesh.materials)count+=range.indexCount;
        if(count){
            glDrawElements(GL_TRIANGLES,static_cast<GLsizei>(count),GL_UNSIGNED_SHORT,nullptr);
            recordIndexedDraw(counters,count);
        }
        };
    for(const auto& mesh:renderer.meshes)if(!publishedVolumeColumn(renderer,{mesh.chunk.x,mesh.chunk.z}))submitMesh(mesh);
    for(const auto& [key,meshes]:renderer.volumeColumns){if(!drawNativeColumn(renderer,key))continue;for(const auto& mesh:meshes)submitMesh(mesh);}
    if(renderer.horizonEnabled){
        counters.viewDistanceChunks=renderer.horizonCoverage.requested;counters.horizonCoverageChunks=renderer.horizonCoverage.presented;
        counters.horizonPreparedChunks=renderer.horizonCoverage.prepared;counters.horizonFallbackChunks=renderer.horizonCoverage.fallback;
        counters.horizonResident=renderer.horizonMeshes.size();counters.horizonPending=renderer.horizon.queue.size()-renderer.horizon.cursor;
        drawHorizon(renderer,frustum,counters);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    drawSurfaceFeatures(renderer,counters);
    if(!renderer.debugMaterialOutput&&!renderer.diagnosticPass)drawPickups(renderer,projection*view,counters);
    drawFluids(renderer,{camera.position.x,camera.position.y,camera.position.z},frustum,counters);
    const auto right=glm::normalize(glm::cross(forward,camera.worldUp));
    drawWaterEffects(renderer,{right.x,right.y,right.z},counters);
    if(renderer.showChunkBorders&&renderer.bordersReady){
        glUseProgram(renderer.lineProgram);glBindVertexArray(renderer.borderVao);glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
        const auto transform=projection*view;glUniformMatrix4fv(renderer.lineTransformLocation,1,GL_FALSE,glm::value_ptr(transform));
        glUniform3f(renderer.lineColorLocation,.2f,.85f,1);glDrawArrays(GL_LINES,0,renderer.borderChunkVertices);recordLineDraw(counters,renderer.borderChunkVertices);
        glUniform3f(renderer.lineColorLocation,1,.75f,.15f);glDrawArrays(GL_LINES,renderer.borderChunkVertices,renderer.borderRegionVertices);recordLineDraw(counters,renderer.borderRegionVertices);
        glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);
    }
    if(!renderer.debugMaterialOutput&&!renderer.diagnosticPass)drawImpact(renderer,selection,projection*view,counters);
    if(!renderer.debugMaterialOutput&&!renderer.diagnosticPass)drawSelectionLines(renderer, selection, projection * view, frameBufferWidth, frameBufferHeight, counters);
    return counters;
}

void shutdownRenderer(RendererState& renderer) {
    releaseWaterEffects(renderer);
    releaseSurfaceFeatures(renderer);
    releaseVolumeRenderer(renderer);
    glDeleteVertexArrays(1,&renderer.borderVao);glDeleteBuffers(1,&renderer.borderVbo);renderer.borderVao=renderer.borderVbo=0;renderer.bordersReady=false;
    releaseHorizonRenderer(renderer);
    glDeleteProgram(renderer.skyProgram);glDeleteVertexArrays(1,&renderer.skyVao);
    renderer.skyProgram=renderer.skyVao=0;
    glDeleteTextures(1,&renderer.blockAtlas);renderer.blockAtlas=0;
    glBindVertexArray(0);
    glUseProgram(0);
    for (GpuChunkMesh& mesh : renderer.meshes) {
        releaseMesh(mesh);
    }
    renderer.meshes.clear();
    glDeleteVertexArrays(1, &renderer.lineVao);
    glDeleteBuffers(1, &renderer.lineVbo);
    glDeleteProgram(renderer.impactProgram);
    glDeleteTextures(1,&renderer.impactTexture);
    glDeleteBuffers(1,&renderer.impactEbo);
    glDeleteVertexArrays(1,&renderer.impactVao);
    renderer.impactEbo=renderer.impactVao=renderer.impactTexture=renderer.impactProgram=renderer.impactStage=0;
    glDeleteProgram(renderer.lineProgram);
    renderer.lineVao = renderer.lineVbo = renderer.lineProgram = 0;
    renderer.lineTransformLocation = renderer.lineColorLocation = -1;
    glDeleteProgram(renderer.shaderProgram);
    renderer.shaderProgram = 0;
    renderer.modelLocation = -1;
    renderer.viewLocation = -1;
    renderer.projectionLocation = -1;
}
