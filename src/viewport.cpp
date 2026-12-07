#include "viewport.h"
#include "engine.h"

Viewport::Viewport(const char* name) : window_name(name) {}

Viewport::~Viewport() {
    if (fbo) {
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &texture);
        glDeleteRenderbuffers(1, &rbo);
    }
}

void Viewport::ResizeFBO(int new_width, int new_height) {
    if (new_width <= 0 || new_height <= 0) return;
    if (fbo != 0 && new_width == width && new_height == height) return;

    width = new_width;
    height = new_height;

    if (fbo) {
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &texture);
        glDeleteRenderbuffers(1, &rbo);
    }

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Color texture
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Depth & stencil renderbuffer
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::BeginRender(float r, float g, float b) {
    ResizeFBO((int)content_size.x, (int)content_size.y);
    if (fbo == 0) return;
    float vertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f, 1.0f
    };
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, width, height);
    glClearColor(r, g, b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void Viewport::EndRender() {
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::DrawUI(double elapsed_time, double delta_time, ImFont* overlay_font) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin(window_name);

    is_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
    is_focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

    // 1. Top Viewport Toolbar
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
    ImGui::BeginChild("##ViewportToolbar", ImVec2(0.0f, 32.0f), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::SetCursorPos(ImVec2(8.0f, 5.0f));

    if (ImGui::Button(is_playing ? "Stop" : "Play")) {
        is_playing = !is_playing;
    }
    ImGui::SameLine();
    ImGui::Checkbox("Wireframe", &wireframe);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100.0f);
    ImGui::SliderFloat("Cam Speed", &camera_speed, 1.0f, 25.0f, "%.1f");

    ImGui::EndChild();
    ImGui::PopStyleVar();

    // 2. 3D Scene Image
    content_size = ImGui::GetContentRegionAvail();
    ImVec2 image_pos = ImGui::GetCursorScreenPos();

    if (texture != 0 && content_size.x > 0 && content_size.y > 0) {
        ImGui::Image((ImTextureID)(intptr_t)texture, content_size, ImVec2(0, 1), ImVec2(1, 0));
    }

    ImGui::End();
    ImGui::PopStyleVar();

}
