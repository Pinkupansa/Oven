#include "UI/ShortcutManager.h"
#include "imgui.h"

// Defined by the GLFW backend of ImGui but not declared in its header. OvenKey has the values of the GLFW keys.
ImGuiKey ImGui_ImplGlfw_KeyToImGuiKey(int keycode, int scancode);

namespace Oven
{
static bool IsPressed(const Shortcut& shortcut)
{
    ImGuiKeyChord keys = ImGui_ImplGlfw_KeyToImGuiKey(shortcut.Key, 0);
    if (shortcut.Ctrl)
        keys |= ImGuiMod_Ctrl; // ImGui swaps Ctrl and Cmd on Mac
    if (shortcut.Shift)
        keys |= ImGuiMod_Shift;

    // False if a text field is using these keys.
    return ImGui::Shortcut(keys, ImGuiInputFlags_RouteGlobal);
}

void ShortcutManager::Add(const std::vector<Shortcut>& shortcuts, const EditorPanel* panel)
{
    for (const Shortcut& shortcut : shortcuts)
        m_Entries.push_back({shortcut, shortcut.Global ? nullptr : panel});
}

void ShortcutManager::Update(const EditorPanel* activePanel)
{
    const Entry* chosen = nullptr;
    for (const Entry& entry : m_Entries)
    {
        // First: ImGui only knows the shortcuts that are tested during the frame.
        if (!IsPressed(entry.Shortcut))
            continue;
        if (entry.Panel && entry.Panel != activePanel)
            continue;
        if (entry.Shortcut.Condition && !entry.Shortcut.Condition())
            continue;

        if (!chosen || (entry.Panel && !chosen->Panel))
            chosen = &entry;
    }

    // An open menu can refer to an entity or a scene that a shortcut would destroy.
    if (chosen && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup))
        chosen->Shortcut.Action();
}
} // namespace Oven
