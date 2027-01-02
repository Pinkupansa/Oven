#pragma once
#include <string>
#include <functional>
#include <vector>
namespace Oven
{
struct MenuEntry
{
    std::string Label;
    std::function<void()> Action;
    std::vector<MenuEntry> Children = {};
    bool Enabled = true;
};

class ContextMenu
{
    std::vector<MenuEntry> m_Entries;
    bool m_OpenRequested = false;

public:
    // Empties the menu and opens it under the mouse: call AddItem right after to fill it.
    void Open();
    // "Create/Folder" adds "Folder" to the "Create" submenu.
    void AddItem(const std::string& path, std::function<void()> action, bool enabled = true);
    void DrawIfOpen();

private:
    void DrawEntries(const std::vector<MenuEntry>& entries);
};

} // namespace Oven