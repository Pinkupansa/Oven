#include "UI/Panels/SceneHierarchyPanel.h"
#include "imgui.h"
#include "Oven/Scene/Components.h"
#include "Oven/Scene/SceneSerializer.h"

namespace Oven
{

void SceneHierarchyPanel::OnImGuiRender()
{
    ImGui::Begin("Scene Entities");
    UpdateActivePanel();
    UIUtils::PanelContentSeparator();
    m_Context->GetActiveScene()->m_Registry.view<NameComponent>().each([&](auto entity, auto nameComponent) {
        DrawEntityNode({entity, m_Context->GetActiveScene().get()});
    });

    UIUtils::CenterElement(100);

    if (UIUtils::TactileGradientButton("Create Entity", {100.0f, 20.0f}))
    {

        Entity e = m_Context->GetActiveScene()->CreateEntity("Entity");
        m_Context->SelectEntity(e);
    }
    if (ImGui::IsMouseDown(0) && ImGui::IsWindowHovered())
        m_Context->ClearSelection();

    if (ImGui::BeginPopupContextWindow(
            "##HierarchyContext", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems
        ))
    {
        if (UIUtils::MenuItem("Create Entity"))
        {
            Entity e = m_Context->GetActiveScene()->CreateEntity("Entity");
            m_Context->SelectEntity(e);
        }
        ImGui::EndPopup();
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
    bool entityDeleted = false;
    bool entityDuplicated = false;

    if (ImGui::IsItemClicked())
    {
        m_Context->SelectEntity(entity);
    }
    if (ImGui::BeginPopupContextItem())
    {
        if (UIUtils::MenuItem("Duplicate Entity"))
            entityDuplicated = true;
        if (UIUtils::MenuItem("Delete Entity"))
            entityDeleted = true;
        ImGui::EndPopup();
    }
    if (opened)
    {
        ImGui::TreePop();
    }
    if (entityDuplicated)
        DuplicateEntity(entity);
    if (entityDeleted)
        DeleteEntity(entity);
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