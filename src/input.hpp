// Input.hpp
#pragma once
#include "engine.h"
#include <array>
#include <cstring>

class Input {
public:
    static void Init(GLFWwindow* window) {
        s_Window = window;

        // Scroll wheel has no polling function in GLFW, so capture it via callback
        glfwSetScrollCallback(window, [](GLFWwindow*, double xoff, double yoff) {
            if (!ImGui::GetIO().WantCaptureMouse) {
                s_ScrollDeltaX += static_cast<float>(xoff);
                s_ScrollDeltaY += static_cast<float>(yoff);
            }
        });
    }

    // Call ONCE at the start of every frame right after glfwPollEvents()
    static void Update() {
        // 1. Copy current states to previous states
        s_PrevKeys = s_CurrKeys;
        s_PrevMouseButtons = s_CurrMouseButtons;
        s_PrevGamepad = s_CurrGamepad;

        // 2. Poll Keyboard
        for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key) {
            s_CurrKeys[key] = (glfwGetKey(s_Window, key) == GLFW_PRESS);
        }

        // 3. Poll Mouse Buttons & Position
        for (int btn = 0; btn <= GLFW_MOUSE_BUTTON_LAST; ++btn) {
            s_CurrMouseButtons[btn] = (glfwGetMouseButton(s_Window, btn) == GLFW_PRESS);
        }

        double mx, my;
        glfwGetCursorPos(s_Window, &mx, &my);
        if (s_FirstMouse) {
            s_PrevMouseX = static_cast<float>(mx);
            s_PrevMouseY = static_cast<float>(my);
            s_FirstMouse = false;
        }
        s_MouseDeltaX = static_cast<float>(mx) - s_PrevMouseX;
        s_MouseDeltaY = static_cast<float>(my) - s_PrevMouseY;
        s_PrevMouseX = static_cast<float>(mx);
        s_PrevMouseY = static_cast<float>(my);

        // 4. Poll First Connected Controller (GLFW_JOYSTICK_1)
        s_GamepadConnected = glfwGetGamepadState(GLFW_JOYSTICK_1, &s_CurrGamepad);
    }

    // Call at the END of every frame to reset per-frame scroll deltas
    static void EndFrame() {
        s_ScrollDeltaX = 0.0f;
        s_ScrollDeltaY = 0.0f;
    }

    // --- KEYBOARD ---
    static bool IsKeyDown(int key) {
        if (ImGui::GetIO().WantCaptureKeyboard) return false;
        return s_CurrKeys[key];
    }

    static bool IsKeyPressed(int key) { // True ONLY on the frame pressed
        if (ImGui::GetIO().WantCaptureKeyboard) return false;
        return s_CurrKeys[key] && !s_PrevKeys[key];
    }

    static bool IsKeyReleased(int key) { // True ONLY on the frame released
        if (ImGui::GetIO().WantCaptureKeyboard) return false;
        return !s_CurrKeys[key] && s_PrevKeys[key];
    }

    // --- MOUSE ---
    static bool IsMouseDown(int button) {
        if (ImGui::GetIO().WantCaptureMouse) return false;
        return s_CurrMouseButtons[button];
    }

    static bool IsMousePressed(int button) {
        if (ImGui::GetIO().WantCaptureMouse) return false;
        return s_CurrMouseButtons[button] && !s_PrevMouseButtons[button];
    }

    static float GetMouseDeltaX() { return ImGui::GetIO().WantCaptureMouse ? 0.0f : s_MouseDeltaX; }
    static float GetMouseDeltaY() { return ImGui::GetIO().WantCaptureMouse ? 0.0f : s_MouseDeltaY; }
    static float GetScrollY()     { return ImGui::GetIO().WantCaptureMouse ? 0.0f : s_ScrollDeltaY; }

    // --- CONTROLLER / GAMEPAD ---
    static bool IsGamepadConnected() { return s_GamepadConnected; }

    static bool IsGamepadButtonDown(int button) {
        return s_GamepadConnected && s_CurrGamepad.buttons[button] == GLFW_PRESS;
    }

    static bool IsGamepadButtonPressed(int button) {
        return s_GamepadConnected &&
               s_CurrGamepad.buttons[button] == GLFW_PRESS &&
               s_PrevGamepad.buttons[button] == GLFW_RELEASE;
    }

    static float GetGamepadAxis(int axis, float deadzone = 0.15f) {
        if (!s_GamepadConnected) return 0.0f;
        float val = s_CurrGamepad.axes[axis];
        return (val > deadzone || val < -deadzone) ? val : 0.0f;
    }

private:
    static inline GLFWwindow* s_Window = nullptr;

    static inline std::array<bool, GLFW_KEY_LAST + 1> s_CurrKeys{};
    static inline std::array<bool, GLFW_KEY_LAST + 1> s_PrevKeys{};

    static inline std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> s_CurrMouseButtons{};
    static inline std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> s_PrevMouseButtons{};

    static inline bool s_FirstMouse = true;
    static inline float s_PrevMouseX = 0.0f, s_PrevMouseY = 0.0f;
    static inline float s_MouseDeltaX = 0.0f, s_MouseDeltaY = 0.0f;
    static inline float s_ScrollDeltaX = 0.0f, s_ScrollDeltaY = 0.0f;

    static inline bool s_GamepadConnected = false;
    static inline GLFWgamepadstate s_CurrGamepad{};
    static inline GLFWgamepadstate s_PrevGamepad{};
};
