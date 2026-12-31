#include "UI/Panels/ScenePanel.h"
#include "Oven/Renderer/Framebuffer.h"
#include <ImGuizmo.h>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include "Oven/Debug/Instrumentor.h"
#include "EditorEvent.h"
namespace Oven
{

uint32_t ScenePanel::s_ScenePanelCount = 0;
uint32_t ScenePanel::s_LastFocusedScenePanelID = 0;
void ScenePanel::OnAttach()
{
    FramebufferSpecs fbSpecs;
    fbSpecs.AttachmentsSpecs = {
        FramebufferTextureFormat::COLOR_UNORM8_RGBA,
        FramebufferTextureFormat::COLOR_INT8_R,
        FramebufferTextureFormat::DEPTH_UNORM24_STENCIL_UINT8
    };
    fbSpecs.Width = 1280;
    fbSpecs.Height = 720;
    m_Framebuffer = Framebuffer::Create(fbSpecs);

    m_Context->SetActiveScene(CreateRef<Scene>());
    m_EditorCamera = EditorCamera(45.0f, 1.778f, 0.1f, 1000.0f, m_Context);
    s_ScenePanelCount++;
    m_ScenePanelID = s_ScenePanelCount;
    m_PanelName = "Scene###" + std::to_string(m_ScenePanelID);
    m_DrawCount = 0;
}

void ScenePanel::OnUpdate()
{
    OVEN_PROFILE_FUNCTION();
    if (s_LastFocusedScenePanelID != m_ScenePanelID && !m_Hovered && m_DrawCount > 20)
        return;
    m_Framebuffer->Bind();
    RenderCommand::SetClearColor({0.1f, 0.1f, 0.1f, 1});
    RenderCommand::Clear();
    m_Framebuffer->ClearColorAttachment(1, -1);

    switch (m_Context->GetSceneState())
    {
        case SceneState::Edit: {
            m_EditorCamera.OnUpdate();
            m_Context->GetActiveScene()->OnEditorUpdate(
                {m_EditorCamera.GetProjection(), m_EditorCamera.GetViewMatrix()}
            );
            break;
        }
        case SceneState::Play: {
            m_Context->GetActiveScene()->OnRuntimeUpdate();
            break;
        }
    }

    m_Framebuffer->Unbind();
    if (m_DrawCount < 30)
        m_DrawCount++;
}
void ScenePanel::OnEvent(Event& e)
{
    if (m_Hovered)
    {
        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<MouseButtonPressedEvent>(OVEN_BIND_EVENT_FN(ScenePanel::OnMouseButtonPressed));
        dispatcher.Dispatch<MouseButtonReleasedEvent>(OVEN_BIND_EVENT_FN(ScenePanel::OnMouseButtonReleased));
        m_EditorCamera.OnEvent(e);
    }
}

void ScenePanel::OnSceneChange() { OnViewportResize(); }

void ScenePanel::OnViewportResize()
{
    m_Context->GetActiveScene()->OnViewportResize(m_ViewportSize.x, m_ViewportSize.y);
    m_EditorCamera.SetViewportSize(m_ViewportSize.x, m_ViewportSize.y);
    m_DrawCount = 0;
}

void ScenePanel::OnNewSelectedEntity()
{
    Entity newSelectedEntity = m_Context->GetSelectedEntity();
    if (newSelectedEntity && newSelectedEntity.HasComponent<TransformComponent>())
    {
        // m_EditorCamera.SetFocalPoint(newSelectedEntity.GetComponent<TransformComponent>().Translation);
    }
}

bool ScenePanel::OnMouseButtonPressed(MouseButtonPressedEvent& e)
{
    if (e.GetMouseButton() == OvenMouseButton::Right)
        ImGui::SetWindowFocus(m_PanelName.c_str());

    if (e.GetMouseButton() == OvenMouseButton::Left)
    {
        m_MousePosOnLastLeftClick = Input::GetMousePositionGLM();
    }
    return false;
}

bool ScenePanel::OnMouseButtonReleased(MouseButtonReleasedEvent& e)
{
    if (Entity out; (Input::GetMousePositionGLM() == m_MousePosOnLastLeftClick) && (MouseRaycast(out)))
    {
        m_Context->SelectEntity(out);
        return true;
    }
    return false;
}

bool ScenePanel::MouseRaycast(Entity& out)
{

    auto [mx, my] = ImGui::GetMousePos();
    mx -= m_ViewportScreenSpaceBounds[0].x;
    my -= m_ViewportScreenSpaceBounds[0].y;
    my = m_ViewportSize.y - my;

    int mouseX = (int)mx;
    int mouseY = (int)my;

    if (mx > 0 && my >= 0 && mx <= m_ViewportSize.x && my <= m_ViewportSize.y)
    {
        m_Framebuffer->Bind();
        int pixelData = m_Framebuffer->ReadPixel(1, mouseX, mouseY);
        if (pixelData >= 0)
            out = {(entt::entity)pixelData, m_Context->GetActiveScene().get()};
        m_Framebuffer->Unbind();
        return true;
    }

    return false;
}

void ScenePanel::OnImGuiRender()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0, 0});
    ImGui::PushID(m_ScenePanelID);
    ImGui::Begin(m_PanelName.c_str());
    UpdateActivePanel();
    m_Focused = ImGui::IsWindowFocused();
    m_Hovered = ImGui::IsWindowHovered();

    if (m_Focused)
        s_LastFocusedScenePanelID = m_ScenePanelID;
    if (m_Focused || m_Hovered) // by default block events is true every frame
        Application::Get().GetImGuiLayer()->SetBlockEvents(false);

    m_EditorCamera.EnableMovement(m_Focused);
    ImVec2 newSize = ImGui::GetContentRegionAvail();
    if (m_ViewportSize != *((glm::vec2*)&newSize))
    {
        m_ViewportSize = {newSize.x, newSize.y};
        m_Framebuffer->Resize((uint32_t)m_ViewportSize.x, (uint32_t)m_ViewportSize.y);
        OnViewportResize();
    }

    uint32_t textureID = m_Framebuffer->GetColorAttachmentRendererID(0);

    auto viewportOffset = ImGui::GetCursorPos();
    ImVec2 screenSpaceMin = {ImGui::GetWindowPos().x + viewportOffset.x, ImGui::GetWindowPos().y + viewportOffset.y};
    m_ViewportScreenSpaceBounds[0] = {screenSpaceMin.x, screenSpaceMin.y};
    m_ViewportScreenSpaceBounds[1] = {screenSpaceMin.x + m_ViewportSize.x, screenSpaceMin.y + m_ViewportSize.y};

    ImGui::Image(
        (ImTextureID)(uintptr_t)textureID, ImVec2{m_ViewportSize.x, m_ViewportSize.y}, ImVec2(0, 1), ImVec2(1, 0)
    );
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
        {
            const auto* path = payload->Data;
            std::filesystem::path scenePath = (const std::filesystem::path::value_type*)path;
            if (scenePath.extension() == ".oven" && m_EventCallback)
            {
                SceneOpenRequestedEvent event(scenePath);
                m_EventCallback(event); // Emission de l'événement
            }
        }
        ImGui::EndDragDropTarget();
    }
    Entity selectedEntity = m_Context->GetSelectedEntity();
    if (selectedEntity != m_LastSelectedEntity)
    {
        m_LastSelectedEntity = selectedEntity;
        OnNewSelectedEntity();
    }
    m_Context->SetIsManipulatingEntity(ImGuizmo::IsUsing());

    const bool editCollider = m_Context->IsEditingCollider() && m_Context->GetSceneState() == SceneState::Edit &&
                              selectedEntity && selectedEntity.HasComponent<ColliderComponent>();
    if (editCollider)
    {
        if (s_LastFocusedScenePanelID == m_ScenePanelID)
        {
            const bool dragging = m_ColliderGizmo.OnImGuiRender(
                {m_EditorCamera.GetViewMatrix(),
                 m_EditorCamera.GetProjection(),
                 m_ViewportScreenSpaceBounds[0],
                 m_ViewportSize},
                selectedEntity.GetComponent<TransformComponent>(),
                selectedEntity.GetComponent<ColliderComponent>(),
                Input::KeyPressed(OvenKey::LeftShift)
            );
            m_Context->SetIsManipulatingEntity(dragging);
        }
    }
    else if (selectedEntity && m_Context->GetCurrentTransformOperation() != NONE)
    {
        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist();

        // CORRECT (uses the bounds calculated right before ImGui::Image)
        ImGuizmo::SetRect(
            m_ViewportScreenSpaceBounds[0].x, m_ViewportScreenSpaceBounds[0].y, m_ViewportSize.x, m_ViewportSize.y
        );
        // Camera
        auto camera = m_Context->GetActiveScene()->GetMainCamera();
        if (camera)
        {
            const glm::mat4 cameraProjection = camera.GetComponent<CameraComponent>().Camera.GetProjection();
            glm::mat4 cameraView = glm::inverse(camera.GetComponent<TransformComponent>().GetTransform());

            // Entity transform
            auto& transformComponent = selectedEntity.GetComponent<TransformComponent>();
            glm::mat4 transform = transformComponent.GetTransform();

            // snapping
            bool snap = Input::KeyPressed(OvenKey::LeftShift);

            float snapValue = 0.5f;
            if (m_Context->GetCurrentTransformOperation() == TransformOperation::ROTATE)
            {
                snapValue = 45.0f;
            }
            float snapValues[3] = {snapValue, snapValue, snapValue};

            // gizmo manipulation

            if (s_LastFocusedScenePanelID == m_ScenePanelID)
            {
                ImGuizmo::Manipulate(
                    glm::value_ptr(m_EditorCamera.GetViewMatrix()),
                    glm::value_ptr(m_EditorCamera.GetProjection()),
                    (ImGuizmo::OPERATION)m_Context->GetCurrentTransformOperation(),
                    (ImGuizmo::MODE)m_Context->GetCurrentTransformOperationMode(),
                    glm::value_ptr(transform),
                    nullptr,
                    snap ? snapValues : nullptr
                );

                if (ImGuizmo::IsUsing())
                {
                    glm::vec3 translation, rotation, scale;
                    Maths::DecomposeTransform(transform, translation, rotation, scale);
                    transformComponent.Translation = translation;
                    transformComponent.Rotation = rotation;
                    transformComponent.Scale = scale;
                }
            }
        }
    }
    ImGui::End();

    ImGui::PopID();
    ImGui::PopStyleVar();
}
} // namespace Oven