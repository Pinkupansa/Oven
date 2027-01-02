#include "UI/Panels/SceneHierarchyPanel.h"
#include "imgui.h"
#include "Oven/Scene/Components.h"
#include "Oven/Scene/SceneSerializer.h"
#include "UI/UIEvents.h"
namespace Oven
{

void SceneHierarchyPanel::OnImGuiRender()
{
    ImGui::Begin("Scene Entities");
    UpdateActivePanel();
    UIUtils::PanelContentSeparator();

    const std::vector<Entity>& entities = m_Context->GetActiveScene()->GetEntities();
    for (auto it = entities.rbegin(); it != entities.rend(); ++it) // the newest first
        DrawEntityNode(*it);

    UIUtils::CenterElement(20);

    if (UIUtils::TactileGradientButton("+", {20.0f, 20.0f}))
        CreateEntity();

    const UIEvents::ClickEvents events = UIEvents::GetEmptySpaceEvents();
    if (events.Clicked)
        m_Context->ClearSelection();
    if (events.RightClicked)
    {
        m_ContextMenu->Open();
        m_ContextMenu->AddItem("Create/Empty", [this] { CreateEntity(); });
        m_ContextMenu->AddItem("Create/Camera", [this] { CreateEntity().AddComponent<CameraComponent>(); });
        m_ContextMenu->AddItem("Create/Sprite", [this] { CreateEntity().AddComponent<SpriteRendererComponent>(); });
    }

    ImGui::End();
}

void SceneHierarchyPanel::DrawEntityNode(Entity entity)
{

    std::string name = entity.GetComponent<NameComponent>().Name;
    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_OpenOnArrow | ((m_Context->GetSelectedEntity() == entity) ? ImGuiTreeNodeFlags_Selected : 0);
    flags |= ImGuiTreeNodeFlags_SpanAvailWidth;
    // Since TreeNodeEx uses header color we need to push it temporarily to orange
    ImGui::PushStyleColor(ImGuiCol_Header, COLOR_HOVERED_DEFAULT);
    bool opened = ImGui::TreeNodeEx((void*)(uint64_t)(uint32_t)entity, flags, "%s", name.c_str());
    ImGui::PopStyleColor();

    const UIEvents::ClickEvents events = UIEvents::GetItemEvents();
    if (events.Clicked)
        m_Context->SelectEntity(entity);
    if (events.RightClicked)
    {
        m_ContextMenu->Open();
        m_ContextMenu->AddItem("Duplicate Entity", [this, entity] { DuplicateEntity(entity); });
        m_ContextMenu->AddItem("Delete Entity", [this, entity] { DeleteEntity(entity); });
    }

    if (opened)
        ImGui::TreePop();
}

std::vector<Shortcut> SceneHierarchyPanel::GetShortcuts()
{
    auto onSelection = [this](void (SceneHierarchyPanel::*action)(Entity)) {
        return [this, action] { (this->*action)(m_Context->GetSelectedEntity()); };
    };
    // Global, to also work from the scene view.
    return {
        {.Key = OvenKey::C, .Ctrl = true, .Global = true, .Action = onSelection(&SceneHierarchyPanel::CopyEntity)},
        {.Key = OvenKey::X, .Ctrl = true, .Global = true, .Action = onSelection(&SceneHierarchyPanel::CutEntity)},
        {.Key = OvenKey::V, .Ctrl = true, .Global = true, .Action = [this] { PasteEntity(); }},
        {.Key = OvenKey::D, .Ctrl = true, .Global = true, .Action = onSelection(&SceneHierarchyPanel::DuplicateEntity)},
        {.Key = OvenKey::Delete, .Global = true, .Action = onSelection(&SceneHierarchyPanel::DeleteEntity)},
        // The delete key of Mac keyboards
        {.Key = OvenKey::Backspace, .Global = true, .Action = onSelection(&SceneHierarchyPanel::DeleteEntity)},
    };
}

Entity SceneHierarchyPanel::CreateEntity()
{
    Entity entity = m_Context->GetActiveScene()->CreateEntity();
    m_Context->SelectEntity(entity);
    return entity;
}

void SceneHierarchyPanel::CopyEntity(Entity entity)
{
    if (entity)
        m_Context->SetClipboard(SceneSerializer(m_Context->GetActiveScene()).EntityToString(entity));
}

void SceneHierarchyPanel::CutEntity(Entity entity)
{
    CopyEntity(entity);
    DeleteEntity(entity);
}

// Edit mode only, like DuplicateEntity: a running scene would give default physics to the new entity.
void SceneHierarchyPanel::PasteEntity()
{
    if (m_Context->GetClipboard().empty() || m_Context->GetSceneState() != SceneState::Edit)
        return;
    SceneSerializer serializer(m_Context->GetActiveScene());
    m_Context->SelectEntity(serializer.EntityFromString(m_Context->GetClipboard()));
}

void SceneHierarchyPanel::DuplicateEntity(Entity entity)
{
    if (entity && m_Context->GetSceneState() == SceneState::Edit)
        m_Context->SelectEntity(m_Context->GetActiveScene()->DuplicateEntity(entity));
}

void SceneHierarchyPanel::DeleteEntity(Entity entity)
{
    if (!entity)
        return;
    if (entity == m_Context->GetSelectedEntity())
        m_Context->ClearSelection();
    m_Context->GetActiveScene()->DestroyEntity(entity);
}

} // namespace Oven