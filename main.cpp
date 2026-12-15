#include <iostream>
#include <GLFW/glfw3.h>

int main() {
    
    int InitializationResult = glfwInit();

    if (InitializationResult == GLFW_FALSE) {
        std::cerr << "Failed to initialize GLFW" << '\n';
        return 1;
    }

    std::cout << "GLFW initialized successfully" << '\n';
    std::cout << "GLFW version: " << glfwGetVersionString() << '\n';

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(960, 540, "Voxel Lab", nullptr, nullptr);

    if (window == nullptr) {
        std::cerr << "Failed to create window or OpenGL context" << '\n';
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    int contextMajor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MAJOR);
    int contextMinor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MINOR);
    std::cout << "OpenGL context: " << contextMajor << "." << contextMinor << '\n';

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        glfwWaitEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}