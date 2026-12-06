#pragma once
#include "engine.h"
#include <functional>

class InputManager {
public:
    using EventCallbackFn = std::function<void(const EngineEvent&)>;

    static void Init(GLFWwindow* window, EventCallbackFn callback) {
        s_Callback = std::move(callback);

        // 1. Register GLFW callbacks BEFORE initializing ImGui backend
        glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int scancode, int action, int mods) {
            // Block game input if typing in an ImGui text box
            if (ImGui::GetIO().WantCaptureKeyboard) return;

            if (action == GLFW_PRESS)
                s_Callback(KeyPressedEvent{ key, false });
            else if (action == GLFW_REPEAT)
                s_Callback(KeyPressedEvent{ key, true });
            else if (action == GLFW_RELEASE)
                s_Callback(KeyReleasedEvent{ key });
        });

        glfwSetCursorPosCallback(window, [](GLFWwindow* w, double xpos, double ypos) {
            if (ImGui::GetIO().WantCaptureMouse) return;
            s_Callback(MouseMovedEvent{ xpos, ypos });
        });

        glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int mods) {
            if (ImGui::GetIO().WantCaptureMouse) return;
            if (action == GLFW_PRESS)
                s_Callback(MouseButtonPressedEvent{ button });
        });

        glfwSetScrollCallback(window, [](GLFWwindow* w, double xoffset, double yoffset) {
            if (ImGui::GetIO().WantCaptureMouse) return;
            s_Callback(MouseScrolledEvent{ xoffset, yoffset });
        });

        // 2. Initialize ImGui with install_callbacks = true to chain everything together
        ImGui_ImplGlfw_InitForOpenGL(window, true);
    }

    // Continuous polling helper (useful for smooth WASD movement in Update())
    static bool IsKeyDown(GLFWwindow* window, int key) {
        if (ImGui::GetIO().WantCaptureKeyboard) return false;
        return glfwGetKey(window, key) == GLFW_PRESS;
    }

private:
    static inline EventCallbackFn s_Callback;
};
