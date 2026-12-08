#pragma once
#include "engine.h"

inline void ApplyLuvsickTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 3.0f;
    style.ChildRounding = 3.0f;
    style.FrameRounding = 3.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 3.0f;
    style.TabRounding = 4.0f;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(9.0f, 7.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.WindowPadding = ImVec2(10.0f, 9.0f);

    ImVec4* colors = style.Colors;
    const ImVec4 charcoal(0.11f, 0.12f, 0.11f, 1.00f);
    const ImVec4 panel(0.15f, 0.16f, 0.15f, 1.00f);
    const ImVec4 raised_panel(0.20f, 0.21f, 0.19f, 1.00f);
    const ImVec4 paper(0.91f, 0.87f, 0.77f, 1.00f);
    const ImVec4 muted_paper(0.67f, 0.63f, 0.54f, 1.00f);
    const ImVec4 teal(0.15f, 0.43f, 0.42f, 1.00f);
    const ImVec4 bright_teal(0.22f, 0.60f, 0.56f, 1.00f);
    const ImVec4 rust(0.85f, 0.30f, 0.21f, 1.00f);
    const ImVec4 bright_rust(0.96f, 0.40f, 0.27f, 1.00f);

    colors[ImGuiCol_Text] = paper;
    colors[ImGuiCol_TextDisabled] = muted_paper;
    colors[ImGuiCol_WindowBg] = charcoal;
    colors[ImGuiCol_ChildBg] = panel;
    colors[ImGuiCol_PopupBg] = raised_panel;
    colors[ImGuiCol_Border] = ImVec4(paper.x, paper.y, paper.z, 0.28f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.25f);

    colors[ImGuiCol_FrameBg] = panel;
    colors[ImGuiCol_FrameBgHovered] = ImVec4(teal.x, teal.y, teal.z, 0.75f);
    colors[ImGuiCol_FrameBgActive] = teal;
    colors[ImGuiCol_TitleBg] = panel;
    colors[ImGuiCol_TitleBgActive] = raised_panel;
    colors[ImGuiCol_TitleBgCollapsed] = charcoal;
    colors[ImGuiCol_MenuBarBg] = panel;
    colors[ImGuiCol_ScrollbarBg] = charcoal;
    colors[ImGuiCol_ScrollbarGrab] = raised_panel;
    colors[ImGuiCol_ScrollbarGrabHovered] = teal;
    colors[ImGuiCol_ScrollbarGrabActive] = bright_teal;
    colors[ImGuiCol_CheckMark] = bright_rust;
    colors[ImGuiCol_SliderGrab] = rust;
    colors[ImGuiCol_SliderGrabActive] = bright_rust;

    colors[ImGuiCol_Button] = teal;
    colors[ImGuiCol_ButtonHovered] = rust;
    colors[ImGuiCol_ButtonActive] = bright_rust;
    colors[ImGuiCol_Header] = teal;
    colors[ImGuiCol_HeaderHovered] = rust;
    colors[ImGuiCol_HeaderActive] = bright_rust;
    colors[ImGuiCol_Separator] = ImVec4(paper.x, paper.y, paper.z, 0.24f);
    colors[ImGuiCol_SeparatorHovered] = bright_teal;
    colors[ImGuiCol_SeparatorActive] = bright_rust;
    colors[ImGuiCol_ResizeGrip] = ImVec4(teal.x, teal.y, teal.z, 0.45f);
    colors[ImGuiCol_ResizeGripHovered] = bright_teal;
    colors[ImGuiCol_ResizeGripActive] = bright_rust;

    colors[ImGuiCol_Tab] = panel;
    colors[ImGuiCol_TabHovered] = rust;
    colors[ImGuiCol_TabSelected] = teal;
    colors[ImGuiCol_TabDimmed] = charcoal;
    colors[ImGuiCol_TabDimmedSelected] = raised_panel;
    colors[ImGuiCol_DockingPreview] = ImVec4(bright_teal.x, bright_teal.y, bright_teal.z, 0.55f);
    colors[ImGuiCol_DockingEmptyBg] = charcoal;
    colors[ImGuiCol_TableHeaderBg] = raised_panel;
    colors[ImGuiCol_TableBorderStrong] = ImVec4(paper.x, paper.y, paper.z, 0.30f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(paper.x, paper.y, paper.z, 0.15f);
    colors[ImGuiCol_TableRowBg] = ImVec4(panel.x, panel.y, panel.z, 0.0f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(paper.x, paper.y, paper.z, 0.045f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(rust.x, rust.y, rust.z, 0.40f);
    colors[ImGuiCol_DragDropTarget] = bright_rust;
    colors[ImGuiCol_NavHighlight] = bright_teal;
    colors[ImGuiCol_NavWindowingHighlight] = paper;
    colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.35f);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.55f);
}
