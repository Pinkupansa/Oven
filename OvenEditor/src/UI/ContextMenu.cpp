#include "UI/ContextMenu.h"
#include <imgui.h>
#define CONTEXT_MENU_ID "##ContextMenu"
namespace Oven
{
static MenuEntry& FindOrAddSubMenu(std::vector<MenuEntry>& entries, const std::string& label)
{
    for (MenuEntry& entry : entries)
        if (entry.Label == label)
            return entry;
    return entries.emplace_back(MenuEntry{label, nullptr});
}

void ContextMenu::Open()
{
    m_Entries.clear();
    m_OpenRequested = true;
}

void ContextMenu::AddItem(const std::string& path, std::function<void()> action, bool enabled)
{
    std::vector<MenuEntry>* entries = &m_Entries;
    size_t start = 0;
    for (size_t slash = path.find('/'); slash != std::string::npos; slash = path.find('/', start))
    {
        entries = &FindOrAddSubMenu(*entries, path.substr(start, slash - start)).Children;
        start = slash + 1;
    }
    entries->push_back({path.substr(start), std::move(action), {}, enabled});
}

void ContextMenu::DrawIfOpen()
{
    // Not in Open: the popup id depends on the window and the PushID of the caller.
    if (m_OpenRequested)
    {
        ImGui::OpenPopup(CONTEXT_MENU_ID);
        m_OpenRequested = false;
    }
    if (ImGui::BeginPopup(CONTEXT_MENU_ID))
    {
        DrawEntries(m_Entries);
        ImGui::EndPopup();
    }
}

void ContextMenu::DrawEntries(const std::vector<MenuEntry>& entries)
{
    for (auto& entry : entries)
    {
        ImGui::BeginDisabled(!entry.Enabled);
        if (entry.Children.empty())
        {
            if (ImGui::MenuItem(entry.Label.c_str()) && entry.Action)
            {
                entry.Action();
            }
        }
        else if (ImGui::BeginMenu(entry.Label.c_str()))
        {
            DrawEntries(entry.Children);
            ImGui::EndMenu();
        }
        ImGui::EndDisabled();
    }
}

} // namespace Oven
