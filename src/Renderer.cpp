// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Renderer.hpp"
#include "Camera.hpp"
#include "World.hpp"

#include <iostream>
#include "stb_image.h"
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <limits>
#include <new>
#include <type_traits>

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
GLuint loadBlockTexture(const char* path) {
    int width = 0;
    int height = 0;
    int sourceChannels = 0;

    // Match top-first image rows to bottom-left UVs
    stbi_set_flip_vertically_on_load(true);
    unsigned char* pixels = stbi_load(path, &width, &height, &sourceChannels, STBI_rgb_alpha);
    if (pixels == nullptr) {
        const char* reason = stbi_failure_reason();
        std::cerr << "Failed to load texture: " << path << '\n';
        if (reason != nullptr) {
            std::cerr << reason << '\n';
        }
        return 0;
    }

    if (width != 64 || height != 64) {
        std::cerr << "Expected a 64x64 texture: " << path << " (got " << width << "x" << height << ")" << '\n';
        stbi_image_free(pixels);
        return 0;
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);
    if (texture == 0) {
        std::cerr << "Failed to create texture object" << '\n';
        stbi_image_free(pixels);
        return 0;
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    // Nearest filtering uses the base image without mipmaps
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Pixels are copied to the GPU; release the CPU allocation
    stbi_image_free(pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    std::cout << "Loaded texture: " << path << " (" << width << "x" << height << ")" << '\n';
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
    static_assert(std::is_standard_layout_v<MeshVertex>, "Vertex offsets require a standard-layout type");
    if (mesh.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())
        || mesh.vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(MeshVertex)
        || mesh.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(std::uint32_t)) {
        std::cerr << "Chunk mesh exceeds OpenGL buffer/count limits" << '\n';
        return false;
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
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(MeshVertex)), mesh.vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, target.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(std::uint32_t)), mesh.indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), reinterpret_cast<const void*>(offsetof(MeshVertex, u)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (!checkGlErrors("chunk mesh upload")) return false;
    target.materials = mesh.materials;
    target.representedBlocks = mesh.representedBlocks;
    return true;
}

bool chunkAddress(const RegionKey& region, int x, int y, int z, GridPosition& result) {
    const long long cx = static_cast<long long>(region[0]) * RegionWidth + x;
    const long long cy = static_cast<long long>(region[1]) * RegionHeight + y;
    const long long cz = static_cast<long long>(region[2]) * RegionDepth + z;
    const long long low = std::numeric_limits<int>::min();
    const long long high = std::numeric_limits<int>::max();
    if (cx < low || cx > high || cy < low || cy > high || cz < low || cz > high) return false;
    result = {static_cast<int>(cx), static_cast<int>(cy), static_cast<int>(cz)};
    return true;
}

} // namespace

bool initializeRenderer(RendererState& renderer, const World& world) {
    try {
        renderer.meshes.reserve(countRegions(world) * RegionChunkCount);
        if (!checkGlErrors("before renderer setup")) return false;
        // Shader sources
        const char* vertexSource = R"GLSL(#version 330 core
    layout(location = 0) in vec3 position;
    layout(location = 1) in vec2 texCoord;
    out vec2 uv;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main() {
        gl_Position = projection * view * model * vec4(position, 1.0);
        uv = texCoord;
    }
    )GLSL";

        const char* fragmentSource = R"GLSL(#version 330 core
    in vec2 uv;
    uniform sampler2D blockTexture;
    out vec4 FragColor;

    void main() {
        FragColor = texture(blockTexture, uv);
    }
    )GLSL";

        // Program and uniform locations
        renderer.shaderProgram = createShaderProgram(vertexSource, fragmentSource);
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

        // Face materials: sides, top and bottom
        const char* texturePaths[BlockMaterialCount] = {
            "assets/textures/blocks/grass_side.png",
            "assets/textures/blocks/grass_top.png",
            "assets/textures/blocks/dirt.png"
        };
        for (std::size_t i = 0; i < BlockMaterialCount; ++i) {
            renderer.blockTextures[i] = loadBlockTexture(texturePaths[i]);
            if (renderer.blockTextures[i] == 0) {
                shutdownRenderer(renderer);
                return false;
            }
        }
        GLint textureLocation = glGetUniformLocation(renderer.shaderProgram, "blockTexture");
        if (textureLocation == -1) {
            std::cerr << "Texture sampler uniform was not found" << '\n';
            shutdownRenderer(renderer);
            return false;
        }
        glUseProgram(renderer.shaderProgram);
        glUniform1i(textureLocation, 0);
        glUseProgram(0);

        if (!checkGlErrors("shader and texture setup")) {
            shutdownRenderer(renderer);
            return false;
        }
        std::size_t vertices = 0, indices = 0, provisional = 0, represented = 0;
        for (const auto& entry : world.regions) {
            for (int y = 0; y < RegionHeight; ++y) {
                for (int z = 0; z < RegionDepth; ++z) {
                    for (int x = 0; x < RegionWidth; ++x) {
                        GridPosition chunk;
                        if (!chunkAddress(entry.first, x, y, z, chunk)) {
                            std::cerr << "Region chunk address is out of range" << '\n';
                            shutdownRenderer(renderer);
                            return false;
                        }
                        const ChunkMeshData mesh = buildChunkMesh(world, chunk);
                        if (mesh.status != SurfaceStatus::Ready) {
                            std::cerr << "Could not build a present chunk mesh" << '\n';
                            shutdownRenderer(renderer);
                            return false;
                        }
                        if (mesh.indices.empty()) continue;
                        // Register ownership before allocating GL objects, including partial failures
                        renderer.meshes.emplace_back();
                        GpuChunkMesh& gpu = renderer.meshes.back();
                        gpu.chunk = chunk;
                        gpu.translation = {
                            static_cast<float>(static_cast<long long>(chunk.x) * ChunkSize - TestSceneOrigin.x) - (TestSceneWidth - 1) * 0.5f,
                            static_cast<float>(static_cast<long long>(chunk.y) * ChunkSize - TestSceneOrigin.y),
                            static_cast<float>(static_cast<long long>(chunk.z) * ChunkSize - TestSceneOrigin.z) - (TestSceneDepth - 1) * 0.5f};
                        if (!uploadMesh(gpu, mesh)) {
                            shutdownRenderer(renderer);
                            return false;
                        }
                        vertices += mesh.vertices.size(); indices += mesh.indices.size();
                        provisional += mesh.missingNeighborFaces; represented += mesh.representedBlocks;
                    }
                }
            }
        }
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

// Draw cached buffers; World queries and uploads belong to construction, not this loop
RenderCounters drawFrame(const RendererState& renderer, const CameraState& camera, int frameBufferWidth, int frameBufferHeight) {
    RenderCounters counters;
    if (frameBufferWidth <= 0 || frameBufferHeight <= 0 || renderer.shaderProgram == 0) return counters;
    const glm::vec3 forward = cameraForward(camera);
    const glm::mat4 view = glm::lookAtRH(camera.position, camera.position + forward, camera.worldUp);
    const float aspect = static_cast<float>(frameBufferWidth) / static_cast<float>(frameBufferHeight);
    const glm::mat4 projection = glm::perspectiveRH_NO(glm::radians(renderer.verticalFovDegrees), aspect, renderer.nearPlane, renderer.farPlane);
    glViewport(0, 0, frameBufferWidth, frameBufferHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(renderer.shaderProgram);
    glUniformMatrix4fv(renderer.viewLocation, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(renderer.projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
    glActiveTexture(GL_TEXTURE0);
    for (const GpuChunkMesh& mesh : renderer.meshes) {
        const glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(mesh.translation[0], mesh.translation[1], mesh.translation[2]));
        glUniformMatrix4fv(renderer.modelLocation, 1, GL_FALSE, glm::value_ptr(model));
        glBindVertexArray(mesh.vao);
        counters.blocksSubmitted += mesh.representedBlocks;
        for (std::size_t material = 0; material < BlockMaterialCount; ++material) {
            const IndexRange& range = mesh.materials[material];
            if (range.indexCount == 0) continue;
            glBindTexture(GL_TEXTURE_2D, renderer.blockTextures[material]);
            const void* offset = range.firstIndex == 0 ? nullptr : reinterpret_cast<const void*>(range.firstIndex * sizeof(std::uint32_t));
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(range.indexCount), GL_UNSIGNED_INT, offset);
            recordIndexedDraw(counters, range.indexCount);
        }
    }
    return counters;
}

void shutdownRenderer(RendererState& renderer) {
    glBindVertexArray(0);
    glUseProgram(0);
    for (GpuChunkMesh& mesh : renderer.meshes) {
        glDeleteVertexArrays(1, &mesh.vao);
        glDeleteBuffers(1, &mesh.vbo);
        glDeleteBuffers(1, &mesh.ebo);
    }
    renderer.meshes.clear();
    glDeleteTextures(static_cast<GLsizei>(BlockMaterialCount), renderer.blockTextures);
    glDeleteProgram(renderer.shaderProgram);
    for (GLuint& texture : renderer.blockTextures) texture = 0;
    renderer.shaderProgram = 0;
    renderer.modelLocation = -1;
    renderer.viewLocation = -1;
    renderer.projectionLocation = -1;
}
