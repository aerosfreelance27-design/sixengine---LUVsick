#pragma once
#include "engine.h"

class Viewport {
public:
    Viewport(const char* name = "Viewport");
    ~Viewport();

    // Binds the FBO, sets glViewport, and clears color/depth buffers
    void BeginRender(float r = 0.18f, float g = 0.28f, float b = 0.42f);
    // Unbinds the FBO back to the default framebuffer
    void EndRender();

    // Renders the ImGui window, toolbar, FBO texture, and pinned HUD overlay
    void DrawUI(double elapsed_time, double delta_time, ImFont* overlay_font = nullptr);

    float GetAspectRatio() const { return height > 0 ? (float)width / (float)height : 1.0f; }
    bool IsHovered() const { return is_hovered; }
    bool IsFocused() const { return is_focused; }

    // Toolbar toggles i can read in renderer/game loop
    bool is_playing = false;
    bool wireframe = false;
    float camera_speed = 5.0f;

private:
    void ResizeFBO(int new_width, int new_height);

    const char* window_name;
    GLuint fbo = 0;
    GLuint texture = 0;
    GLuint rbo = 0;

    int width = 1280;
    int height = 720;
    ImVec2 content_size = ImVec2(1280.0f, 720.0f);

    bool is_hovered = false;
    bool is_focused = false;
};
