// Use the standard streams for startup diagnostics and GLFW for window management.
#include <iostream>
#include <glad/gl.h>
#include <GLFW/glfw3.h>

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

void main() {
    gl_Position = vec4(position, 1.0);
}
)GLSL";

    const char* fragmentSource = R"GLSL(#version 330 core
out vec4 FragColor;

void main() {
    FragColor = vec4(1.0, 0.5, 0.2, 1.0);
}
)GLSL";

    GLuint shaderProgram = createShaderProgram(vertexSource, fragmentSource);
    if (shaderProgram == 0) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    const float vertices[] = {
        -0.50f, -0.50f, 0.0f, // 0: Bottom left.
         0.50f, -0.50f, 0.0f, // 1: Bottom right.
         0.50f,  0.50f, 0.0f,  // 2: Top right.
         -0.50f,  0.50f, 0.0f  // 3: Top left.
    };

    // Two counterclockwise triangles share corners 0 and 2.
    const unsigned int indices[] = {
        0, 1, 2, // First triangle.
        2, 3, 0  // Second triangle.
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

    // Attribute 0 reads three adjacent floats, starting at byte offset zero.
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // The clear color stays in the context until we change it.
    glClearColor(0.10f, 0.20f, 0.35f, 1.0f);

    // The picture is static, so render once per event rather than spinning while idle.
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        // The framebuffer size can change when the window is resized, so query it each frame.
        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        
        // Use equal pixel scale on both axes to keep the shape square.
        int viewportSide = framebufferWidth;
        if (framebufferHeight < viewportSide) {
            viewportSide = framebufferHeight;
        }
        int viewportX = (framebufferWidth - viewportSide) / 2;
        int viewportY = (framebufferHeight - viewportSide) / 2;
        glViewport(viewportX, viewportY, viewportSide, viewportSide);

        // Clear the framebuffer to the color we set earlier.
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shaderProgram);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

        // Present the rendered image to the window and wait for user input.
        glfwSwapBuffers(window);
        glfwWaitEvents();
    }

    // Release GPU objects before destroying the context that owns them.
    glBindVertexArray(0);
    glUseProgram(0);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteProgram(shaderProgram);

    // Destroying the window also invalidates its context and window handle.
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}