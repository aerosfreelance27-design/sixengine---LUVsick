#include "camera_controller.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float Pi = 3.14159265358979323846f;

using Vector3 = CameraController::Vector3;

Vector3 Add(Vector3 a, Vector3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vector3 Scale(Vector3 value, float amount) {
    return {value.x * amount, value.y * amount, value.z * amount};
}

Vector3 Normalize(Vector3 value) {
    const float length = std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
    return length > 0.0f ? Scale(value, 1.0f / length) : Vector3{0.0f, 0.0f, 0.0f};
}

Vector3 Cross(Vector3 a, Vector3 b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

float Dot(Vector3 a, Vector3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 GetForward(float yaw, float pitch) {
    const float yaw_radians = yaw * Pi / 180.0f;
    const float pitch_radians = pitch * Pi / 180.0f;
    return Normalize({
        std::cos(yaw_radians) * std::cos(pitch_radians),
        std::sin(pitch_radians),
        std::sin(yaw_radians) * std::cos(pitch_radians)
    });
}
}

void CameraController::Update(GLFWwindow* window, float delta_time, bool viewport_focused,
                              bool keyboard_captured, float move_speed) {
    const bool wants_mouse_look = viewport_focused &&
                                  glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    if (wants_mouse_look && !mouse_look_active) {
        glfwGetCursorPos(window, &last_mouse_x, &last_mouse_y);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        mouse_look_active = true;
    } else if (!wants_mouse_look && mouse_look_active) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        mouse_look_active = false;
    }

    if (mouse_look_active) {
        double mouse_x;
        double mouse_y;
        glfwGetCursorPos(window, &mouse_x, &mouse_y);
        yaw += static_cast<float>(mouse_x - last_mouse_x) * 0.1f;
        pitch -= static_cast<float>(mouse_y - last_mouse_y) * 0.1f;
        pitch = std::clamp(pitch, -89.0f, 89.0f);
        last_mouse_x = mouse_x;
        last_mouse_y = mouse_y;
    }

    if (!viewport_focused || keyboard_captured) {
        return;
    }

    const Vector3 forward = GetForward(yaw, pitch);
    const Vector3 world_up{0.0f, 1.0f, 0.0f};
    const Vector3 right = Normalize(Cross(forward, world_up));
    Vector3 movement{0.0f, 0.0f, 0.0f};

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) movement = Add(movement, forward);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) movement = Add(movement, Scale(forward, -1.0f));
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) movement = Add(movement, right);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) movement = Add(movement, Scale(right, -1.0f));
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) movement = Add(movement, world_up);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) movement = Add(movement, Scale(world_up, -1.0f));

    if (movement.x != 0.0f || movement.y != 0.0f || movement.z != 0.0f) {
        position = Add(position, Scale(Normalize(movement), move_speed * delta_time));
    }
}

void CameraController::FocusOn(Vector3 target, float distance) {
    const Vector3 forward = GetForward(yaw, pitch);
    const float safe_distance = std::max(distance, 0.1f);
    position = {
        target.x - forward.x * safe_distance,
        target.y - forward.y * safe_distance,
        target.z - forward.z * safe_distance
    };
}

std::array<float, 16> CameraController::GetViewMatrix() const {
    const Vector3 forward = GetForward(yaw, pitch);
    const Vector3 side = Normalize(Cross(forward, {0.0f, 1.0f, 0.0f}));
    const Vector3 up = Cross(side, forward);

    return {
        side.x, up.x, -forward.x, 0.0f,
        side.y, up.y, -forward.y, 0.0f,
        side.z, up.z, -forward.z, 0.0f,
        -Dot(side, position), -Dot(up, position), Dot(forward, position), 1.0f
    };
}

std::array<float, 16> CameraController::GetProjectionMatrix(float aspect_ratio) const {
    constexpr float near_plane = 0.1f;
    constexpr float far_plane = 100.0f;
    constexpr float field_of_view = 45.0f * Pi / 180.0f;
    const float safe_aspect_ratio = aspect_ratio > 0.0f ? aspect_ratio : 1.0f;
    const float focal_length = 1.0f / std::tan(field_of_view * 0.5f);

    return {
        focal_length / safe_aspect_ratio, 0.0f, 0.0f, 0.0f,
        0.0f, focal_length, 0.0f, 0.0f,
        0.0f, 0.0f, -(far_plane + near_plane) / (far_plane - near_plane), -1.0f,
        0.0f, 0.0f, -(2.0f * far_plane * near_plane) / (far_plane - near_plane), 0.0f
    };
}
