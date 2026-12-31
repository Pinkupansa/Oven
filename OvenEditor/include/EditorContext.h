#pragma once
#include "Oven.h"
namespace Oven
{
enum class SceneState { Edit = 0, Play = 1 };
enum TransformOperation { TRANSLATE = 7, ROTATE = 120, SCALE = 896, NONE = -1 };
enum TransformOperationMode { LOCAL = 0, WORLD };
class EditorPanel;
struct EditorContext
{
private:
    Ref<Scene> m_CurrentScene = nullptr;
    Entity m_SelectedEntity = {entt::null, nullptr};
    std::string m_Clipboard;
    TransformOperation m_CurrentTransformOperation = TransformOperation::TRANSLATE;
    TransformOperationMode m_CurrentTransformOpMode;
    bool m_IsManipulatingEntity = false;
    bool m_IsEditingCollider = false;
    SceneState m_SceneState = SceneState::Edit;
    EditorPanel* m_ActivePanel = nullptr;

public:
    EditorContext() = default;

    EditorContext(const Ref<Scene>& scene) : m_CurrentScene(scene) {}

    Ref<Scene> GetActiveScene() const { return m_CurrentScene; }
    void SetActiveScene(const Ref<Scene>& scene)
    {
        m_CurrentScene = scene;
        ClearSelection();
    }

    void SelectEntity(Entity entity)
    {
        if (entity != m_SelectedEntity)
            m_IsEditingCollider = false;
        m_SelectedEntity = entity;
    }
    void ClearSelection() { SelectEntity({entt::null, nullptr}); }
    Entity GetSelectedEntity() const { return m_SelectedEntity; }

    // An entity in the format of the scene files, so that it can be pasted after its deletion or in another scene.
    const std::string& GetClipboard() const { return m_Clipboard; }
    void SetClipboard(const std::string& entity) { m_Clipboard = entity; }

    TransformOperation GetCurrentTransformOperation() { return m_CurrentTransformOperation; }
    void SetTransformOperation(TransformOperation op)
    {
        m_CurrentTransformOperation = op;
        m_IsEditingCollider = false;
    }

    TransformOperationMode GetCurrentTransformOperationMode() { return m_CurrentTransformOpMode; }
    void SetTransformOperationMode(TransformOperationMode mode) { m_CurrentTransformOpMode = mode; }

    // The panel that has the focus, nullptr if none has it.
    EditorPanel* GetActivePanel() const { return m_ActivePanel; }
    void SetActivePanel(EditorPanel* panel) { m_ActivePanel = panel; }

    SceneState GetSceneState() { return m_SceneState; }
    void SetSceneState(SceneState state) { m_SceneState = state; }

    // While true, the collider gizmo replaces the transform gizmo.
    bool IsEditingCollider() { return m_IsEditingCollider; }
    void SetIsEditingCollider(bool isEditing) { m_IsEditingCollider = isEditing; }

    bool IsManipulatingEntity() { return m_IsManipulatingEntity; }
    void SetIsManipulatingEntity(bool isManipulating) { m_IsManipulatingEntity = isManipulating; }
};

} // namespace Oven