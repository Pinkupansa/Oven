#pragma once
#include "Oven.h"
#include <unordered_map>
#include "UI/Panels/EditorPanel.h"
#include "EditorContext.h"
#include <filesystem>
#include "EditorEvent.h"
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
    void SetDefaultTheme();
    void ApplyTheme();
    bool OnKeyTyped(KeyPressedEvent& e);
    bool OnSceneOpenRequested(SceneOpenRequestedEvent& e);
    bool OnSceneStateChange(SceneStateChangeEvent& e);
    // Must be called before replacing the active scene.
    void StopRuntime();
    void NewScene();
    void OpenSceneDialog();
    void OpenScene(std::string& filepath);
    void OpenScene(const std::filesystem::path& filepath);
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

    Ref<Scene> m_EditorScene, m_RuntimeScene;

    uint32_t m_MapWidth, m_MapHeight;

    // Panels
    std::vector<Scope<EditorPanel>> m_Panels;
    EditorContext m_Context;
};
} // namespace Oven