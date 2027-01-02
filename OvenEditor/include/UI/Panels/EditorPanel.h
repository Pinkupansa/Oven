#pragma once
#include "EditorContext.h"
#include "UI/ShortcutManager.h"
#include "UI/UIUtils.h"
#include "Oven/Events/Event.h"
#include "UI/ContextMenu.h"
namespace Oven
{

class EditorPanel
{

public:
    virtual ~EditorPanel() = default;
    virtual void OnImGuiRender() = 0;
    virtual void OnUpdate() {}
    virtual void OnEvent(Event& e) {}
    virtual void OnSceneChange() {}
    virtual void OnAttach() {}
    virtual std::vector<Shortcut> GetShortcuts() { return {}; }

    void SetContext(EditorContext* context) { m_Context = context; }
    void SetContextMenu(ContextMenu* menu) { m_ContextMenu = menu; }

    using EventCallbackFn = std::function<void(Event&)>;
    void SetEventCallback(const EventCallbackFn& callback) { m_EventCallback = callback; }

    template <typename T>
        requires std::is_base_of_v<EditorPanel, T>
    static Scope<T> CreatePanel(EditorContext* context, ContextMenu* contextMenu)
    {
        auto panel = CreateScope<T>();
        panel->SetContext(context);
        panel->SetContextMenu(contextMenu);
        panel->OnAttach();
        return panel;
    }

protected:
    EditorPanel() = default;
    // Must be called right after ImGui::Begin.
    void UpdateActivePanel()
    {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows))
            m_Context->SetActivePanel(this);
    }

    EditorContext* m_Context;
    ContextMenu* m_ContextMenu;
    EventCallbackFn m_EventCallback;
};

} // namespace Oven