#pragma once

struct EditorKeybindActions {
    bool focus_selected = false;
    bool delete_selected = false;
    bool import_model = false;
};

EditorKeybindActions ProcessEditorKeybinds(bool modal_open);
