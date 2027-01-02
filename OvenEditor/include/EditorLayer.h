#pragma once
#include "Oven.h"
#include <unordered_map>
#include "UI/Panels/EditorPanel.h"
#include "UI/ShortcutManager.h"
#include "EditorContext.h"
#include <filesystem>
#include "EditorEvent.h"
#include "UI/ContextMenu.h"
namespace Oven
{
class EditorLayer : public Layer
{
public:
    EditorLayer();
    virtual ~EditorLayer() = default;
    void OnUpdate() override;
    void OnImGuiRender() override;
    void OnAttach() override;
    void OnDetach() override;
    void OnEvent(Event& e) override;

private:
    friend class ScenePanel;
    void DrawMenuBar();
    void AddShortcuts();
    void SetDefaultTheme();
    void ApplyTheme();
    bool OnSceneOpenRequested(SceneOpenRequestedEvent& e);
    bool OnSceneStateChange(SceneStateChangeEvent& e);
    // Must be called before replacing the active scene.
    void StopRuntime();
    void NewScene();
    void OpenSceneDialog();
    void OpenScene(const std::filesystem::path& filepath);
    // The only place that replaces the edited scene, so that it always matches m_CurrentScenePath.
    void SetEditorScene(const Ref<Scene>& scene, const std::filesystem::path& filepath);
    void SaveScene();
    void SaveSceneAsDialog();
    void OnSceneChange();

private:
    Ref<Shader> m_FlatColorShader;
    Ref<VertexArray> m_SquareVA;
    glm::vec4 m_SquareColor = {0.2, 0.9, 0.1, 1};
    Ref<Texture2D> m_SandTexture;
    Ref<Texture2D> m_CheckerboardTexture;
    Ref<Texture2D> m_SpriteSheet;
    Ref<SubTexture2D> m_DirtTexture;
    Ref<SubTexture2D> m_WaterTexture;

    Ref<Scene> m_EditorScene;

    uint32_t m_MapWidth, m_MapHeight;

    // Panels
    std::vector<Scope<EditorPanel>> m_Panels;
    ContextMenu m_ContextMenu;
    EditorContext m_Context;
    ShortcutManager m_ShortcutManager;

    std::filesystem::path m_CurrentScenePath; // empty if the scene was never saved
};
} // namespace Oven