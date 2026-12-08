#include "engine.h"
#include "audio_player.h"
#include <iostream>

GLFWwindow* main_window = nullptr;
ImFont* defaultFont = nullptr;
ImFont* titleFont = nullptr;

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // Required on macOS

    main_window = glfwCreateWindow(1440, 900, "LUVsick Engine", NULL, NULL);
    if (!main_window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(main_window);
    glfwSwapInterval(1); // Enable VSync

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    // 1. Create ImGui context FIRST
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // 2. Configure IO flags AFTER CreateContext()
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    // The first font loaded automatically becomes the default font
    defaultFont = io.Fonts->AddFontFromFileTTF("external/fonts/Grungeldana.ttf", 18.0f);
    titleFont = io.Fonts->AddFontFromFileTTF("external/fonts/AngelicWar.ttf", 28.0f);

    // 3. Apply style
    ApplyLuvsickTheme();
    // 4. Initialize Platform & Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(main_window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    StartBackgroundAudio(LUVSICK_STARTUP_AUDIO_PATH, true);

    // Run engine loop (from loop.cpp)
    loop();

    StopBackgroundAudio();

    // Clean up ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}
