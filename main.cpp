// Use the standard streams for startup diagnostics and GLFW for window management.
#include <iostream>
#include <glad/gl.h>
#include <GLFW/glfw3.h>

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

    // The clear color stays in the context until we change it.
    glClearColor(0.10f, 0.20f, 0.35f, 1.0f);

    // This window is idle between events, so let the CPU sleep until input arrives.
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        // Present the first frame before waiting for user input.
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);

        // The scene is static. Redraw when another event arrives.
        glfwWaitEvents();
    }

    // Destroying the window also invalidates its context and window handle.
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}