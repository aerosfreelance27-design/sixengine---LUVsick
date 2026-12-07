#pragma once
#include "engine.h"

inline void ApplyLuvsickTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 0.0f;
    style.ChildRounding     = 0.0f;
    style.FrameRounding     = 0.0f;
    style.GrabRounding      = 0.0f;
    style.TabRounding       = 0.0f;
    style.WindowBorderSize  = 1.5f;
    style.FrameBorderSize   = 1.0f;
    style.ItemSpacing       = ImVec2(8, 6);
    style.FramePadding      = ImVec2(6, 4);

    ImVec4* colors = style.Colors;
    // Charcoal panels & paper accents
    colors[ImGuiCol_WindowBg]             = ImVec4(0.11f, 0.11f, 0.10f, 1.00f); // #1C1B1A Charcoal
    colors[ImGuiCol_ChildBg]              = ImVec4(0.11f, 0.11f, 0.10f, 1.00f);
    colors[ImGuiCol_PopupBg]              = ImVec4(0.14f, 0.13f, 0.12f, 0.98f);
    colors[ImGuiCol_Border]               = ImVec4(0.88f, 0.85f, 0.78f, 0.45f); // Warm paper edge

    // Paper header bars (like "SCENE HIERARCHY" & "INSPECTOR")
    colors[ImGuiCol_TitleBg]              = ImVec4(0.89f, 0.86f, 0.79f, 1.00f); // #E3DCC9 Paper
    colors[ImGuiCol_TitleBgActive]        = ImVec4(0.92f, 0.89f, 0.82f, 1.00f);
    colors[ImGuiCol_Text]                 = ImVec4(0.91f, 0.88f, 0.82f, 1.00f); // Off-white ink

    // Input boxes & controls
    colors[ImGuiCol_FrameBg]              = ImVec4(0.16f, 0.16f, 0.15f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]       = ImVec4(0.22f, 0.21f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBgActive]        = ImVec4(0.20f, 0.45f, 0.48f, 1.00f); // Muted Teal

    // Buttons & Tabs
    colors[ImGuiCol_Button]               = ImVec4(0.20f, 0.45f, 0.48f, 1.00f); // Teal accent
    colors[ImGuiCol_ButtonHovered]        = ImVec4(0.82f, 0.28f, 0.24f, 1.00f); // LUVsick Red hover
    colors[ImGuiCol_CheckMark]            = ImVec4(0.82f, 0.28f, 0.24f, 1.00f); // Red checkmark
    colors[ImGuiCol_Tab]                  = ImVec4(0.15f, 0.14f, 0.13f, 1.00f);
    colors[ImGuiCol_TabSelected]          = ImVec4(0.89f, 0.86f, 0.79f, 1.00f);
    colors[ImGuiCol_DockingEmptyBg]       = ImVec4(0.14f, 0.13f, 0.12f, 0.98f); // Paper canvas behind windows
}
