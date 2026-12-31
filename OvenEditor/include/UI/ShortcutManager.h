#pragma once
#include <functional>
#include <vector>

namespace Oven
{
class EditorPanel;

struct Shortcut
{
    int Key; // OvenKey, as printed on the keyboard
    bool Ctrl = false; // Cmd on Mac
    bool Shift = false;
    bool Global = false; // for a shortcut declared by a panel: works even if the panel is not active
    std::function<bool()> Condition = nullptr; // optional
    std::function<void()> Action;
};

class ShortcutManager
{
public:
    // With a panel, the shortcuts only work while it is active, except the global ones.
    void Add(const std::vector<Shortcut>& shortcuts, const EditorPanel* panel = nullptr);

    // Runs the shortcut that was just pressed. Must be called every frame.
    // If several have the same keys, the one of the active panel is chosen.
    void Update(const EditorPanel* activePanel);

private:
    struct Entry
    {
        Oven::Shortcut Shortcut;
        const EditorPanel* Panel;
    };
    std::vector<Entry> m_Entries;
};
} // namespace Oven
