#pragma once
#include "Oven.h"
#include "UI/Panels/EditorPanel.h"

namespace Oven
{
class SceneHierarchyPanel : public EditorPanel
{
private:
    void DrawEntityNode(Entity entity);
    Entity CreateEntity(); // and selects it

    // They do nothing if there is no entity.
    void CopyEntity(Entity entity);
    void CutEntity(Entity entity);
    void DuplicateEntity(Entity entity);
    void DeleteEntity(Entity entity);
    void PasteEntity();

public:
    void OnImGuiRender() override;
    std::vector<Shortcut> GetShortcuts() override;
};
} // namespace Oven
