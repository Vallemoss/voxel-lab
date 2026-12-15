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

    glfwTerminate();
    return 0;
}