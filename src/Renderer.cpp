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

// Count the same indexed submissions sent to OpenGL
void submitIndexedTriangles(RenderCounters& counters, GLsizei indexCount, const void* indexOffset) {
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, indexOffset);
    recordIndexedDraw(counters, static_cast<std::size_t>(indexCount));
}

} // namespace

// Renderer initialization
bool initializeRenderer(RendererState& renderer) {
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
    const char* texturePaths[] = {
        "assets/textures/blocks/grass_side.png",
        "assets/textures/blocks/grass_top.png",
        "assets/textures/blocks/dirt.png"
    };
    for (int i = 0; i < 3; ++i) {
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

    // Cube geometry
    const float vertices[] = {
        // Position: x, y, z          UV: u, v
        // Front: +Z, vertices 0..3.
        -0.5f, -0.5f,  0.5f,         0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,         1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,         1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,         0.0f, 1.0f,
        // Back: -Z, vertices 4..7.
         0.5f, -0.5f, -0.5f,         0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,         1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,         1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,         0.0f, 1.0f,
        // Left: -X, vertices 8..11.
        -0.5f, -0.5f, -0.5f,         0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,         1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,         1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,         0.0f, 1.0f,
        // Right: +X, vertices 12..15.
         0.5f, -0.5f,  0.5f,         0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,         1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,         1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,         0.0f, 1.0f,
        // Top: +Y, vertices 16..19.
        -0.5f,  0.5f,  0.5f,         0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,         1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,         1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,         0.0f, 1.0f,
        // Bottom: -Y, vertices 20..23.
        -0.5f, -0.5f, -0.5f,         0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,         1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,         1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,         0.0f, 1.0f
    };

    const unsigned int indices[] = {
         0,  1,  2,  2,  3,  0, // Front.
         4,  5,  6,  6,  7,  4, // Back.
         8,  9, 10, 10, 11,  8, // Left.
        12, 13, 14, 14, 15, 12, // Right.
        16, 17, 18, 18, 19, 16, // Top.
        20, 21, 22, 22, 23, 20  // Bottom.
    };

    // Geometry upload and vertex layout
    glGenVertexArrays(1, &renderer.vao);
    glGenBuffers(1, &renderer.vbo);
    glGenBuffers(1, &renderer.ebo);

    if (renderer.vao == 0 || renderer.vbo == 0 || renderer.ebo == 0) {
        std::cerr << "Failed to create geometry objects" << '\n';
        shutdownRenderer(renderer);
        return false;
    }

    glBindVertexArray(renderer.vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // The element buffer binding belongs to the active VAO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<const void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Depth testing and background color
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearDepth(1.0);

    glClearColor(0.10f, 0.20f, 0.35f, 1.0f);

    return true;
}

// World rendering: reuse one cube mesh for every occupied cell
RenderCounters drawFrame(const RendererState& renderer, const CameraState& camera, const World& world, int frameBufferWidth, int frameBufferHeight) {
    RenderCounters counters;
    if (frameBufferWidth <= 0 || frameBufferHeight <= 0) {
        return counters;
    }

    // Frame-wide view and projection
    const glm::vec3 forward = cameraForward(camera);
    const glm::mat4 view = glm::lookAtRH(camera.position, camera.position + forward, camera.worldUp);
    glViewport(0, 0, frameBufferWidth, frameBufferHeight);
    const float aspect = static_cast<float>(frameBufferWidth) / static_cast<float>(frameBufferHeight);
    const glm::mat4 projection = glm::perspectiveRH_NO(glm::radians(renderer.verticalFovDegrees), aspect, renderer.nearPlane, renderer.farPlane);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(renderer.shaderProgram);
    glUniformMatrix4fv(renderer.viewLocation, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(renderer.projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(renderer.vao);

    // Scan the display fixture in global data coordinates; preserve its visual framing
    const float centerX = static_cast<float>(TestSceneWidth - 1) * 0.5f;
    const float centerZ = static_cast<float>(TestSceneDepth - 1) * 0.5f;
    for (int y = 0; y < TestSceneHeight; ++y) {
        for (int z = 0; z < TestSceneDepth; ++z) {
            for (int x = 0; x < TestSceneWidth; ++x) {
                const BlockQuery sample = queryBlock(world, TestSceneOrigin.x + x, TestSceneOrigin.y + y, TestSceneOrigin.z + z);
                if (sample.status != BlockQueryStatus::Available || sample.type == BlockType::Air) {
                    continue;
                }
                const BlockType type = sample.type;
                ++counters.blocksSubmitted;
                const glm::vec3 position(static_cast<float>(x) - centerX, static_cast<float>(y), static_cast<float>(z) - centerZ);
                const glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
                glUniformMatrix4fv(renderer.modelLocation, 1, GL_FALSE, glm::value_ptr(model));

                // Dirt uses one material for all faces
                if (type == BlockType::Dirt) {
                    glBindTexture(GL_TEXTURE_2D, renderer.blockTextures[2]);
                    submitIndexedTriangles(counters, 36, nullptr);
                    continue;
                }

                // Grass material groups: sides, top, bottom; offsets are bytes
                glBindTexture(GL_TEXTURE_2D, renderer.blockTextures[0]);
                submitIndexedTriangles(counters, 24, nullptr);
                glBindTexture(GL_TEXTURE_2D, renderer.blockTextures[1]);
                submitIndexedTriangles(counters, 6, reinterpret_cast<const void*>(24 * sizeof(unsigned int)));
                glBindTexture(GL_TEXTURE_2D, renderer.blockTextures[2]);
                submitIndexedTriangles(counters, 6, reinterpret_cast<const void*>(30 * sizeof(unsigned int)));
            }
        }
    }
    return counters;
}

// GPU cleanup: the owning context must still be current
void shutdownRenderer(RendererState& renderer) {
    glBindVertexArray(0);
    glUseProgram(0);
    glDeleteVertexArrays(1, &renderer.vao);
    glDeleteBuffers(1, &renderer.vbo);
    glDeleteBuffers(1, &renderer.ebo);
    glDeleteTextures(3, renderer.blockTextures);
    glDeleteProgram(renderer.shaderProgram);

    // Clear handles so repeated cleanup remains safe
    renderer.vao = 0;
    renderer.vbo = 0;
    renderer.ebo = 0;
    renderer.shaderProgram = 0;
    for (GLuint& texture : renderer.blockTextures) {
        texture = 0;
    }
    renderer.modelLocation = -1;
    renderer.viewLocation = -1;
    renderer.projectionLocation = -1;
}
