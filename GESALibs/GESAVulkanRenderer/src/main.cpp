#include <GLFW/glfw3.h>
#include <iostream>

int main() {
    if (!glfwInit()) {
        std::cerr << "Fallo al iniciar GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); // no preparar contexto OpenGL, usaremos Vulkan

    GLFWwindow* window = glfwCreateWindow(800, 600, "GESA Vulkan Renderer", nullptr, nullptr);
    if (!window) {
        std::cerr << "Fallo al crear la ventana\n";
        glfwTerminate();
        return -1;
    }

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}