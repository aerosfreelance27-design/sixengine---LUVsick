#include <iostream>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

GLFWwindow* main_window;

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    main_window = glfwCreateWindow(800, 600, "LUVsick Engine", NULL, NULL);
    if (!main_window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(main_window);

    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    while (!glfwWindowShouldClose(main_window)) {
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(main_window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

