#pragma once
#include "engine.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <algorithm>

enum class InputDevice { Keyboard, MouseButton, GamepadButton, GamepadAxis };
enum class TriggerType { Pressed, Held, Released };

struct InputBinding {
    InputDevice device;
    int code;           // GLFW_KEY_*, GLFW_MOUSE_BUTTON_*, or GLFW_GAMEPAD_*
    float scale = 1.0f; // Used for axes (e.g., -1.0f for 'S' or 'A', +1.0f for 'W' or 'D')
};

class InputActions {
public:
    using ActionCallback = std::function<void()>;

    // --- 1. REGISTER BINDINGS ---
    static void BindAction(const std::string& actionName, InputBinding binding) {
        s_Bindings[actionName].push_back(binding);
    }

    // --- 2. EVENT-DRIVEN CALLBACKS (Optional) ---
    // Subscribe a function to fire automatically when an action triggers
    static void OnAction(const std::string& actionName, TriggerType trigger, ActionCallback callback) {
        s_Listeners[actionName].push_back({ trigger, std::move(callback) });
    }

    // --- 3. PER-FRAME UPDATE (Dispatches subscribed callbacks) ---
    // Call right after Input::Update()
    static void ProcessEvents() {
        for (auto& [actionName, listeners] : s_Listeners) {
            for (auto& listener : listeners) {
                bool triggered = false;
                if (listener.trigger == TriggerType::Pressed)  triggered = IsActionPressed(actionName);
                if (listener.trigger == TriggerType::Held)     triggered = IsActionDown(actionName);
                if (listener.trigger == TriggerType::Released) triggered = IsActionReleased(actionName);

                if (triggered && listener.callback) {
                    listener.callback();
                }
            }
        }
    }

    // --- 4. POLLING QUERIES (Use inside Update() loops) ---
    static bool IsActionPressed(const std::string& actionName) {
        auto it = s_Bindings.find(actionName);
        if (it == s_Bindings.end()) return false;

        for (const auto& b : it->second) {
            if (b.device == InputDevice::Keyboard      && Input::IsKeyPressed(b.code)) return true;
            if (b.device == InputDevice::MouseButton   && Input::IsMousePressed(b.code)) return true;
            if (b.device == InputDevice::GamepadButton && Input::IsGamepadButtonPressed(b.code)) return true;
        }
        return false;
    }

    static bool IsActionDown(const std::string& actionName) {
        auto it = s_Bindings.find(actionName);
        if (it == s_Bindings.end()) return false;

        for (const auto& b : it->second) {
            if (b.device == InputDevice::Keyboard      && Input::IsKeyDown(b.code)) return true;
            if (b.device == InputDevice::MouseButton   && Input::IsMouseDown(b.code)) return true;
            if (b.device == InputDevice::GamepadButton && Input::IsGamepadButtonDown(b.code)) return true;
        }
        return false;
    }

    static bool IsActionReleased(const std::string& actionName) {
        auto it = s_Bindings.find(actionName);
        if (it == s_Bindings.end()) return false;

        for (const auto& b : it->second) {
            if (b.device == InputDevice::Keyboard && Input::IsKeyReleased(b.code)) return true;
            // Extend Input.hpp with IsMouseReleased / IsGamepadButtonReleased if needed
        }
        return false;
    }

    // Returns combined value in [-1.0f, 1.0f] across keyboard keys and analog sticks
    static float GetAxis(const std::string& axisName) {
        auto it = s_Bindings.find(axisName);
        if (it == s_Bindings.end()) return 0.0f;

        float total = 0.0f;
        for (const auto& b : it->second) {
            if (b.device == InputDevice::Keyboard && Input::IsKeyDown(b.code)) {
                total += b.scale;
            } else if (b.device == InputDevice::GamepadAxis) {
                total += Input::GetGamepadAxis(b.code) * b.scale;
            }
        }
        return std::clamp(total, -1.0f, 1.0f);
    }

    static void ClearBindings(const std::string& actionName) {
        s_Bindings[actionName].clear();
    }

private:
    struct Listener {
        TriggerType trigger;
        ActionCallback callback;
    };

    static inline std::unordered_map<std::string, std::vector<InputBinding>> s_Bindings;
    static inline std::unordered_map<std::string, std::vector<Listener>> s_Listeners;
};
