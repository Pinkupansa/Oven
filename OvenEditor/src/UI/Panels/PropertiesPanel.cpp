#include "UI/Panels/PropertiesPanel.h"
#include "imgui.h"
#include <cctype>
#include <cstring> // En C++
#include <glm/gtc/type_ptr.hpp>
#include "UI/UIUtils.h"
#include "Oven/Scene/TypeRegistry.h"
#include <filesystem>

namespace Oven
{
static std::string DisplayName(std::string typeName) // "SpriteRendererComponent" -> "Sprite Renderer"
{
    constexpr std::string_view suffix = "Component";
    if (typeName.ends_with(suffix))
        typeName.resize(typeName.size() - suffix.size());

    std::string result;
    for (const char letter : typeName)
    {
        if (std::isupper(letter) && !result.empty() && std::islower(result.back()))
            result += ' ';
        result += letter;
    }
    return result;
}

void PropertiesPanel::OnImGuiRender()
{
    ImGui::Begin("Properties");
    UpdateActivePanel();
    UIUtils::PanelContentSeparator();
    Entity entity = m_Context->GetSelectedEntity();
    if (entity)
    {
        DrawSelectionComponents();
        UIUtils::CenterElement(100);
        if (UIUtils::TactileGradientButton("Add Component", {100, 20}))
            ImGui::OpenPopup("AddComponent");

        if (ImGui::BeginPopup("AddComponent"))
        {
            for (const auto& type : TypeRegistry::Get().Components)
            {
                // TODO: list the scripts instead, once a NativeScriptComponent knows the name of its script
                if (type.Name == "NativeScriptComponent" || entity.HasComponent(type.Id))
                    continue;

                if (UIUtils::MenuItem(DisplayName(type.Name).c_str()))
                {
                    entity.AddComponent(type.Id);
                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::EndPopup();
        }
    }

    ImGui::End();
}

void PropertiesPanel::DrawSelectionComponents()
{
    Entity entity = m_Context->GetSelectedEntity();
    if (entity) //
    {

        if (entity.HasComponent<NameComponent>())
        {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 24.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2{4, 4});
            auto& name = entity.GetComponent<NameComponent>().Name;

            char buffer[256] = {}; // Initialise tous les éléments à 0 (remplace memset)
            snprintf(buffer, sizeof(buffer), "%s", name.c_str());

            if (UIUtils::InputField("Name", buffer))
            {
                name = buffer; // Conversion implicit into std::string
            }
            ImGui::PopStyleVar();
        }

        UIUtils::DrawComponent<TransformComponent>("Transform", entity, [](auto& transformComponent) {
            UIUtils::DrawVec3Control("Translation", transformComponent.Translation);

            glm::vec3 rotation = glm::degrees(transformComponent.Rotation);
            UIUtils::DrawVec3Control("Rotation", rotation);
            transformComponent.Rotation = glm::radians(rotation);
            UIUtils::DrawVec3Control("Scale", transformComponent.Scale, 1.0f);
        });
        UIUtils::DrawComponent<CameraComponent>("Camera", entity, [](auto& cameraComponent) {
            auto& camera = cameraComponent.Camera;

            // IsMain
            UIUtils::Checkbox("Is Main", cameraComponent.IsMain);

            // Projection Type
            {
                const char* projectionTypeStrings[] = {"Perspective", "Orthographic"};
                SceneCamera::ProjectionType projType = camera.GetProjectionType();
                UIUtils::DrawComboControl("Projection", projType, projectionTypeStrings, 2);
                camera.SetProjectionType(projType);
            }

            // Aspect Ratio Mode
            {
                const char* aspectRatioModeStrings[] = {"Adaptive", "Fixed"};
                UIUtils::DrawComboControl("Aspect Ratio", cameraComponent.AspectRatioMode, aspectRatioModeStrings, 2);
            }

            // Perspective Properties
            if (cameraComponent.Camera.GetProjectionType() == SceneCamera::ProjectionType::Perspective)
            {
                float projFov = glm::degrees(camera.GetPerspectiveVerticalFOV());
                if (UIUtils::DrawFloatControl("Vertical FOV", projFov))
                    camera.SetPerspectiveVerticalFOV(glm::radians(projFov));

                float projNear = camera.GetPerspectiveNearClip();
                if (UIUtils::DrawFloatControl("Near Clip", projNear))
                    camera.SetPerspectiveNearClip(projNear);

                float projFar = camera.GetPerspectiveFarClip();
                if (UIUtils::DrawFloatControl("Far Clip", projFar))
                    camera.SetPerspectiveFarClip(projFar);
            }

            // Orthographic Properties
            if (cameraComponent.Camera.GetProjectionType() == SceneCamera::ProjectionType::Orthographic)
            {
                float orthoSize = camera.GetOrthographicSize();
                if (UIUtils::DrawFloatControl("Size", orthoSize, 1))
                    camera.SetOrthographicSize(orthoSize);

                float orthoNear = camera.GetOrthographicNearClip();
                if (UIUtils::DrawFloatControl("Near Clip", orthoNear, 0.1f))
                    camera.SetOrthographicNearClip(orthoNear);

                float orthoFar = camera.GetOrthographicFarClip();
                if (UIUtils::DrawFloatControl("Far Clip", orthoFar))
                    camera.SetOrthographicFarClip(orthoFar);
            }
        });

        UIUtils::DrawComponent<SpriteRendererComponent>("Sprite Renderer", entity, [](auto& component) {
            ImGui::ColorEdit4("Color", glm::value_ptr(component.Color));
            ImGui::Button("Texture", ImVec2(100.0f, 0.0f));
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
                {
                    std::filesystem::path path = (const std::filesystem::path::value_type*)payload->Data;
                    if (path.extension() == ".jpg" || path.extension() == ".png" || path.extension() == ".jpeg")
                    {
                        component.Texture = AssetManager::GetAsset<Texture2D>(AssetManager::ImportAsset(path));
                    }
                }
                ImGui::EndDragDropTarget();
            }

            UIUtils::DrawVec2Control("Tiling Factor", component.TilingFactor, 1.0f);
        });

        UIUtils::DrawComponent<RigidbodyComponent>("Rigidbody", entity, [](auto& component) {
            const char* bodyTypesStrings[] = {"Static", "Kinematic", "Dynamic"};
            bool change = false;
            change |= UIUtils::DrawComboControl("Type", component.Specs.Type, bodyTypesStrings, 3);
            change |= UIUtils::DrawFloatControl("Drag", component.Specs.LinearDamping);
            change |= UIUtils::DrawFloatControl("Angular Drag", component.Specs.AngularDamping);
        });

        UIUtils::DrawComponent<ColliderComponent>("Collider", entity, [this](auto& component) {
            if (m_Context->GetSceneState() == SceneState::Edit)
            {
                const bool editing = m_Context->IsEditingCollider();
                if (UIUtils::TactileGradientButton(
                        editing ? "Done###EditCollider" : "Edit Collider###EditCollider", {100, 20}
                    ))
                    m_Context->SetIsEditingCollider(!editing);
            }

            constexpr float columnWidth = 100.0f;
            constexpr float dragSpeed = 0.01f;
            constexpr float minSize = 0.01f;

            // Shape: same order as the alternatives of ColliderGeometry2D
            const char* shapeStrings[] = {"Box", "Circle"};
            const int previousShape = static_cast<int>(component.Geometry.index());
            int shape = previousShape;
            UIUtils::DrawComboControl("Shape", shape, shapeStrings, 2);
            if (shape != previousShape)
            {
                if (shape == 0)
                    component.Geometry = BoxGeometry2D{};
                else
                    component.Geometry = CircleGeometry2D{};
            }

            if (auto* box = std::get_if<BoxGeometry2D>(&component.Geometry))
            {
                glm::vec2 size = box->HalfExtents * 2.0f;
                if (UIUtils::DrawVec2Control("Size", size, 1.0f, columnWidth, dragSpeed))
                    box->HalfExtents = glm::max(size, glm::vec2(minSize)) * 0.5f;
            }
            else if (auto* circle = std::get_if<CircleGeometry2D>(&component.Geometry))
            {
                if (UIUtils::DrawFloatControl("Radius", circle->Radius, 0.5f, columnWidth, dragSpeed))
                    circle->Radius = glm::max(circle->Radius, minSize);
            }

            // Placement relative to the entity
            UIUtils::DrawVec2Control("Offset", component.Offset, 0.0f, columnWidth, dragSpeed);
            float rotation = glm::degrees(component.Rotation);
            if (UIUtils::DrawFloatControl("Rotation", rotation, 0.0f, columnWidth, 1.0f))
                component.Rotation = glm::radians(rotation);

            // Material
            if (UIUtils::DrawFloatControl("Friction", component.Specs.Friction, 0.6f, columnWidth, dragSpeed))
                component.Specs.Friction = glm::max(component.Specs.Friction, 0.0f);
            if (UIUtils::DrawFloatControl("Bounciness", component.Specs.Restitution, 0.0f, columnWidth, dragSpeed))
                component.Specs.Restitution = glm::clamp(component.Specs.Restitution, 0.0f, 1.0f);
            UIUtils::Checkbox("Is Trigger", component.Specs.IsTrigger);
        });
    }
}
} // namespace Oven