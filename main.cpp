// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

// Use the standard streams for startup diagnostics and GLFW for window management.
#include <iostream>
#include <cmath>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include "stb_image.h"
#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtc/type_ptr.hpp>
struct CameraState {
    glm::vec3 position{2.0f, 1.5f, 3.0f};
    glm::vec3 worldUp{0.0f, 1.0f, 0.0f};
    float yawDegrees = 0.0f;
    float pitchDegrees = 0.0f;
    float moveSpeed = 3.0f;
    float mouseSensitivity = 0.10f;
    bool mouseCaptured = false;
    bool firstMouseSample = true;
    bool leftMouseWasDown = false;
    bool resetKeyWasDown = false;
    bool focusLost = false;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
};

void resetCameraPose(CameraState& camera) {
    camera.position = glm::vec3(2.0f, 1.5f, 3.0f);
    const glm::vec3 direction = glm::normalize(-camera.position);
    camera.yawDegrees = glm::degrees(std::atan2(direction.z, direction.x));
    camera.pitchDegrees = glm::degrees(std::asin(direction.y));
    camera.firstMouseSample = true;
}

glm::vec3 cameraFoward(const CameraState& camera) {
    const float yaw = glm::radians(camera.yawDegrees);
    const float pitch = glm::radians(camera.pitchDegrees);
    const glm::vec3 direction(std::cos(yaw) * std::cos(pitch), std::sin(pitch), std::sin(yaw) * std::cos(pitch));
    return glm::normalize(direction);
}

float cameraDeltaTime(double elapsedSeconds) {
    // Limit a long interruption instead of apllying one very large camera step.
    return static_cast<float>(glm::clamp(elapsedSeconds, 0.0, 0.1));
}

void moveCamera(CameraState& camera, const glm::vec3& movement, float deltaTime) {
    const float lenght = glm::length(movement);
    if (lenght > 0.0f) {
        camera.position += (movement / lenght) * camera.moveSpeed * deltaTime;
    }
}

void applyMouseLook(CameraState& camera, double x, double y) {
    if (!camera.mouseCaptured) {
        return;
    }
    if (camera.firstMouseSample) {
        camera.lastMouseX = x;
        camera.lastMouseY = y;
        camera.firstMouseSample = false;
        return;
    }

    const float dx = static_cast<float>(x - camera.lastMouseX);
    const float dy = static_cast<float>(camera.lastMouseY - y);
    camera.lastMouseX = x;
    camera.lastMouseY = y;

    // Mouse displacement is already accumulated; it is not a per-second velocity.
    camera.yawDegrees += dx * camera.mouseSensitivity;
    camera.pitchDegrees += dy * camera.mouseSensitivity;
    camera.yawDegrees = std::remainder(camera.yawDegrees, 360.0f);
    camera.pitchDegrees = glm:: clamp(camera.pitchDegrees, -89.0f, 89.0f);
}

void setMouseCapture(GLFWwindow* window, CameraState& camera, bool captured) {
    if (camera.mouseCaptured == captured){
        return;
    }
    camera.mouseCaptured = captured;
    camera.firstMouseSample = true;
    glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (glfwRawMouseMotionSupported() == GLFW_TRUE) {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
    }
}

void onWindowFocus (GLFWwindow* window, int focused) {
    auto* camera = static_cast<CameraState*>(glfwGetWindowUserPointer(window));
    if (camera != nullptr && focused == GLFW_FALSE) {
        // Latch the event even if focus returns before the next frame.
        camera->focusLost = true;
    }
}

void updateCameraInput(GLFWwindow* window, CameraState& camera, float deltaTime) {
    const bool leftMouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool escapeDown = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    const bool resetDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;

    if (escapeDown) {
        setMouseCapture(window, camera, false);
    } else if (leftMouseDown && !camera.leftMouseWasDown) {
        setMouseCapture(window, camera, true);
    }
    camera.leftMouseWasDown = leftMouseDown;

    if (resetDown && !camera.resetKeyWasDown) {
        resetCameraPose(camera);
    }
    camera.resetKeyWasDown = resetDown;
    if (!camera.mouseCaptured) {
        return;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    applyMouseLook(camera, mouseX, mouseY);

    const glm::vec3 forward = cameraFoward(camera);
    const glm::vec3 right = glm::normalize(glm::cross(forward, camera.worldUp));
    glm::vec3 movement(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) movement += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) movement -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) movement += right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) movement -= right;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) movement += camera.worldUp;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) movement -= camera.worldUp;
    moveCamera(camera, movement, deltaTime); 
}
    
GLuint compileShader (GLenum shaderType, const char* source) {
    // Reject a missing source before passing its pointer to the driver.
    if (source == nullptr) {
        std::cerr << "Shader source is null" << '\n';
        return 0;
    }
    GLuint shader = glCreateShader(shaderType);
    if (shader == 0) {
        std::cerr << "Failed to create shader object" << '\n';
        return 0;
    }

    // Supply one source string, then ask the driver to compile its GLSL.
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

    // The linked program keeps what it needs after the shader objects are removed.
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

GLuint loadBlockTexture(const char* path) {
    int width = 0;
    int height = 0;
    int sourceChannels = 0;

    // Match the file's top-first rows to our bottom-left UV convention.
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

    //Enforce this lesson's block-tile contract before creating a GPU object.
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
    //  The four channel conversion makes each row 64 * 4 bytes, aligned to four.
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    // A non-mipmap minification filter makes the base image sufficient.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // OpenGL copied the pixels; release the decoder's separete CPU allocation.
    stbi_image_free(pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    std::cout << "Loaded texture: " << path << " (" << width << "x" << height << ")" << '\n';
    return texture;
}

int main() {
    
    // Check initialization before asking GLFW to create any resources.
    int initializationResult = glfwInit();

    if (initializationResult == GLFW_FALSE) {
        std::cerr << "Failed to initialize GLFW" << '\n';
        return 1;
    }

    // Report the library build separately from the OpenGL version supplied by the driver.
    std::cout << "GLFW initialized successfully" << '\n';
    std::cout << "GLFW version: " << glfwGetVersionString() << '\n';

    // Request a Core context with at least the features of OpenGL 3.3.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    // The two null arguments select windowed mode and no resource sharing.
    GLFWwindow* window = glfwCreateWindow(960, 540, "Voxel Lab", nullptr, nullptr);

    // GLFW is running even if window creation fails, so release it before returning.
    if (window == nullptr) {
        std::cerr << "Failed to create window or OpenGL context" << '\n';
        glfwTerminate();
        return 1;
    }

    // Select this window's context before looking up OpenGL functions.
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // Pass the lookup function itself so GLAD can request each OpenGL entry point.
    int loadedVersion = gladLoadGL(glfwGetProcAddress);
    if (loadedVersion == 0 || !GLAD_GL_VERSION_3_3) {
        std::cerr << "Failed to load OpenGL 3.3 functions" << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // The driver can supply a newer context than the minimum we requested.
    int contextMajor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MAJOR);
    int contextMinor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MINOR);
    std::cout << "OpenGL context: " << contextMajor << "." << contextMinor << '\n';


    // Raw string literals keep the GLSL source readable across multiple lines
    const char* vertexSource = R"GLSL(#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 texCoord;
out vec2 uv;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    // Transform local coordinates into clip space; The GPU handles division by w.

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

    GLuint shaderProgram = createShaderProgram(vertexSource, fragmentSource);
    if (shaderProgram == 0) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    GLint modelLocation = glGetUniformLocation(shaderProgram, "model");
    GLint viewLocation = glGetUniformLocation(shaderProgram, "view");
    GLint projectionLocation = glGetUniformLocation(shaderProgram, "projection");
    if (modelLocation == -1 || viewLocation == -1 || projectionLocation == -1) {
        std::cerr << "Transform uniform was not found" << '\n';
        glDeleteProgram(shaderProgram);
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // This is a C++ array of separete texture objects, not a GPU texture array.
    GLuint blockTextures[3] = {};
    const char* texturePaths[] = {
        "assets/textures/blocks/grass_side.png",
        "assets/textures/blocks/grass_top.png",
        "assets/textures/blocks/dirt.png"
    };
    for (int i = 0; i < 3; ++i) {
        blockTextures[i] = loadBlockTexture(texturePaths[i]);
        if (blockTextures[i] == 0) {
            // Unused zero entries are ignored, so partial loading is safe to clean up.
            glDeleteTextures(3, blockTextures);
            glDeleteProgram(shaderProgram);
            glfwDestroyWindow(window);
            glfwTerminate();
            return 1;
        }
    }

    // All three material groups reuse texture unit 0 and the same sampler.
    GLint textureLocation = glGetUniformLocation(shaderProgram, "blockTexture");
    if (textureLocation == -1) {
        std::cerr << "Texture sampler uniform was not found" << '\n';
        glDeleteTextures(3, blockTextures);
        glDeleteProgram(shaderProgram);
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    glUseProgram(shaderProgram);
    glUniform1i(textureLocation, 0);
    glUseProgram(0);

    const float vertices[] = {
        // Position: x, y, z            UV: u, v
        // Front: +Z, vertices 0..3.
        -0.5f, -0.5f,  0.5f,            0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,            1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,            1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,            0.0f, 1.0f,
        // Back: -Z, vertices 4..7.
         0.5f, -0.5f, -0.5f,            0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,            1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,            1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,            0.0f, 1.0f,
        // Left: -X, vertices 8..11.
        -0.5f, -0.5f, -0.5f,            0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,            1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,            1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,            0.0f, 1.0f,
        // Right: +X, vertices 12..15.
         0.5f, -0.5f,  0.5f,            0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,            1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,            1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,            0.0f, 1.0f,
        // Top: +Y, vertices 16..19.
        -0.5f,  0.5f,  0.5f,            0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,            1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,            1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,            0.0f, 1.0f,
        // Bottom: -Y, vertices 20..23.
        -0.5f, -0.5f, -0.5f,            0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,            1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,            1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,            0.0f, 1.0f
    };
 
    const unsigned int indices[] = {
         0,  1,  2,  2,  3,  0, // Front.
         4,  5,  6,  6,  7,  4, // Back.
         8,  9, 10, 10, 11,  8, // Left.
        12, 13, 14, 14, 15, 12, // Right.
        16, 17, 18, 18, 19, 16, // Top.
        20, 21, 22, 22, 23, 20  // Bottom.
    };

    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // The element buffer binding belongs to the currently bound VAO. 
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Each complete vertex contains three position floats and two UV floats.
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<const void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Keep the closest fragment when faces overlap in screen space.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearDepth(1.0f);

    // The clear color stays in the context until we change it.
    glClearColor(0.10f, 0.20f, 0.35f, 1.0f);

    // Identity keeps the cube centered in world space without changing its size .
    glm::mat4 model(1.0f);
    CameraState camera;
    resetCameraPose(camera);
    glfwSetWindowUserPointer(window, &camera);
    glfwSetWindowFocusCallback(window, onWindowFocus);

    const float verticalFovDegrees = 45.0f;
    const float nearPlane = 0.1f;
    const float farPlane = 100.0f;
    std::cout << "Controls: click to capture; WASD to move, E/Q up/down; Escape realeses; R resets" << '\n';

    double previousTime = glfwGetTime();
    bool wasActive = false;

    // Process input and render continuously while the window is active.
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        glfwPollEvents();
        if (glfwWindowShouldClose(window) == GLFW_TRUE) {
            break;
        }
        const double now = glfwGetTime();
        double elapsedSeconds = now - previousTime;
        previousTime = now;

        if (camera.focusLost) {
            setMouseCapture(window, camera, false);
            camera.focusLost = false;
            wasActive = false;
        }

        int frameBufferWidth = 0;
        int frameBufferHeight = 0;
        glfwGetFramebufferSize(window, &frameBufferWidth, &frameBufferHeight);
        const bool hasFocus = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
        const bool minimized = glfwGetWindowAttrib(window, GLFW_ICONIFIED) == GLFW_TRUE;
        if (!hasFocus || minimized || frameBufferWidth <= 0 || frameBufferHeight <= 0){
            setMouseCapture(window, camera, false);
            camera.firstMouseSample = true;
            wasActive = false;
            // Pause this prototype while inactive; keep processing window events.
            glfwWaitEventsTimeout(0.1);
            previousTime = glfwGetTime();
            continue; 
        }

        if (!wasActive) {
            elapsedSeconds = 0.0;
            camera.firstMouseSample = true;
            // A click used only to activate the window must not recapture mouse.
            camera.leftMouseWasDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            camera.resetKeyWasDown = glfwGetMouseButton(window, GLFW_KEY_R) == GLFW_PRESS;
        }
        wasActive = true;
        if (elapsedSeconds > 0.1) {
            camera.firstMouseSample = true;
        }
        const float deltaTime = cameraDeltaTime(elapsedSeconds);
        updateCameraInput(window, camera, deltaTime);
        const glm::vec3 forward = cameraFoward(camera);
        glm::mat4 view = glm::lookAtRH(camera.position, camera.position + forward, camera.worldUp);

        glViewport(0, 0, frameBufferWidth, frameBufferHeight);
        const float aspect = static_cast<float>(frameBufferWidth) / static_cast<float>(frameBufferHeight);
        glm::mat4 projection = glm::perspectiveRH_NO(glm::radians(verticalFovDegrees), aspect, nearPlane, farPlane);

        // Clear the framebuffer to the color we set earlier.
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);
        // GLM provides column-major floats; upload each matrix without transposing it.
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(vao);

        // The first 24 indices describe four sides sharing one material.
        glBindTexture(GL_TEXTURE_2D, blockTextures[0]);
        glDrawElements(GL_TRIANGLES, 24, GL_UNSIGNED_INT, nullptr);
        // Offsets are measured in bytes inside the bound element buffer.
        glBindTexture(GL_TEXTURE_2D, blockTextures[1]);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, reinterpret_cast<const void*>(24 * sizeof(unsigned int)));
        glBindTexture(GL_TEXTURE_2D, blockTextures[2]);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, reinterpret_cast<const void*>(30 * sizeof(unsigned int)));

        // VSync can pace presentation; elapsed time determines camera displacement.
        glfwSwapBuffers(window);
    }

    setMouseCapture(window, camera, false);
    glfwSetWindowFocusCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);

    // Release GPU objects before destroying the context that owns them.
    glBindVertexArray(0);
    glUseProgram(0);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteTextures(3, blockTextures);
    glDeleteProgram(shaderProgram);

    // Destroying the window also invalidates its context and window handle.
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}