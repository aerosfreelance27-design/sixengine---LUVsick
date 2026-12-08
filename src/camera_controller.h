#pragma once

#include "engine.h"
#include <array>

class CameraController {
public:
    struct Vector3 {
        float x;
        float y;
        float z;
    };

    void Update(GLFWwindow* window, float delta_time, bool viewport_focused,
                bool keyboard_captured, float move_speed);
    void FocusOn(Vector3 target, float distance);

    std::array<float, 16> GetViewMatrix() const;
    std::array<float, 16> GetProjectionMatrix(float aspect_ratio) const;

private:
    Vector3 position{2.0f, 1.5f, 3.0f};
    float yaw = -123.7f;
    float pitch = -21.0f;
    bool mouse_look_active = false;
    double last_mouse_x = 0.0;
    double last_mouse_y = 0.0;
};
