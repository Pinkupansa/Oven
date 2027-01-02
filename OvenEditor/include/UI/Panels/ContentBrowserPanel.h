#pragma once
#include "Oven/ovenpch.h"
#include "Oven/Renderer/Texture.h"
#include "UI/Panels/EditorPanel.h"
#include "UI/UIEvents.h"
#include <filesystem>
namespace Oven
{
using DirectoryEntry = std::__1::__fs::filesystem::directory_entry;
class ContentBrowserPanel : public EditorPanel
{
public:
    ContentBrowserPanel();
    void OnImGuiRender() override;
    void OnEvent(Event& e) override;
    void OnAttach() override;

private:
    std::unordered_map<std::string, Ref<Texture2D>> m_Thumbnails; // by path
    std::filesystem::path m_CurrentDirectory;
    std::filesystem::path m_SelectedFile;
    struct IconTheme
    {
        Ref<Texture2D> FolderIcon;
        Ref<Texture2D> CppIcon;
        Ref<Texture2D> HeaderIcon;
        Ref<Texture2D> CSharpIcon;
        Ref<Texture2D> ImageIcon;
        Ref<Texture2D> PrefabIcon;
        Ref<Texture2D> SceneIcon;
        Ref<Texture2D> DefaultIcon;
    };

    Ref<Texture2D> GetFileIcon(const DirectoryEntry& p);
    UIEvents::ClickEvents DrawFileItem(const DirectoryEntry& p);
    void RenderFileThumbnail(const DirectoryEntry& p);
    IconTheme m_IconTheme;
};
} // namespace Oven