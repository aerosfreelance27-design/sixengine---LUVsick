#include "keybinds.h"
#include "engine.h"

EditorKeybindActions ProcessEditorKeybinds(bool modal_open) {
    EditorKeybindActions actions;
    const ImGuiIO& io = ImGui::GetIO();
    if (modal_open || io.WantTextInput) {
        return actions;
    }

    actions.focus_selected = ImGui::IsKeyPressed(ImGuiKey_F);
    actions.delete_selected =
        ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_Backspace);
    actions.import_model = (io.KeySuper || io.KeyCtrl) && ImGui::IsKeyPressed(ImGuiKey_I);
    return actions;
}