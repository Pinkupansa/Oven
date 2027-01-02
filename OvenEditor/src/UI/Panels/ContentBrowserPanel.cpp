#include "UI/Panels/ContentBrowserPanel.h"
#include "Oven/Scene/AssetManager.h"
namespace Oven
{

static std::filesystem::path s_AssetsPath = "OvenEditor/assets";
static float padding = 16.0f;
static float thumbnailSize = 64.0f;

ContentBrowserPanel::ContentBrowserPanel() : m_CurrentDirectory(s_AssetsPath) {}
void ContentBrowserPanel::OnImGuiRender()
{
    ImGui::Begin("Browser");
    UpdateActivePanel();
    if (m_CurrentDirectory != s_AssetsPath)
    {
        if (ImGui::Button("<-"))
        {
            m_CurrentDirectory = m_CurrentDirectory.parent_path();
        }
    }

    float cellSize = thumbnailSize + padding;

    float panelWidth = ImGui::GetContentRegionAvail().x;
    int columnCount = (int)(panelWidth / cellSize);
    if (columnCount < 1)
        columnCount = 1;

    ImGui::Columns(columnCount, 0, false);
    for (auto& p : std::filesystem::directory_iterator(m_CurrentDirectory))
    {

        auto relativePath = std::filesystem::relative(p, s_AssetsPath);
        if (p.path().extension() == OVEN_META_FILE_EXTENSION)
            continue;

        const UIEvents::ClickEvents events = DrawFileItem(p);
        if (events.Clicked || events.RightClicked)
            m_SelectedFile = p.path();
        if (events.DoubleClicked && p.is_directory())
            m_CurrentDirectory /= p.path().filename();

        ImGui::NextColumn();
    }
    ImGui::Columns(1);

    const UIEvents::ClickEvents events = UIEvents::GetEmptySpaceEvents();
    if (events.Clicked)
        m_SelectedFile.clear();
    if (events.RightClicked)
    {
        m_ContextMenu->Open();
        m_ContextMenu->AddItem("Create Script", nullptr); // TODO
    }

    ImGui::End();
}
void ContentBrowserPanel::OnEvent(Event& e) {}

void ContentBrowserPanel::OnAttach()
{
    AssetManager::ScanAssets(s_AssetsPath);
    m_IconTheme.FolderIcon = Texture2D::Create("OvenEditor/resources/icons/folder.png");
    m_IconTheme.ImageIcon = Texture2D::Create("OvenEditor/resources/icons/image.png");
    m_IconTheme.PrefabIcon = Texture2D::Create("OvenEditor/resources/icons/object.png");
    m_IconTheme.CppIcon = Texture2D::Create("OvenEditor/resources/icons/cpp.png");
    m_IconTheme.HeaderIcon = Texture2D::Create("OvenEditor/resources/icons/header.png");
    m_IconTheme.CSharpIcon = Texture2D::Create("OvenEditor/resources/icons/csharp.png");
    m_IconTheme.DefaultIcon = Texture2D::Create("OvenEditor/resources/icons/default.png");
    m_IconTheme.SceneIcon = Texture2D::Create("OvenEditor/resources/icons/scene.png");
}

Ref<Texture2D> ContentBrowserPanel::GetFileIcon(const DirectoryEntry& p)
{
    std::filesystem::path path = p.path();
    std::string extension = path.extension().string();
    if (extension == ".png")
    {
        auto [it, isNew] = m_Thumbnails.try_emplace(path.string());
        if (isNew)
            it->second = AssetManager::GetAsset<Texture2D>(AssetManager::ImportAsset(path));
        return it->second ? it->second : m_IconTheme.ImageIcon;
    }

    if (extension == ".prefab")
    {
        return m_IconTheme.PrefabIcon;
    }
    if (extension == ".cpp")
    {
        return m_IconTheme.CppIcon;
    }
    if (extension == ".h" || extension == ".hpp")
    {
        return m_IconTheme.HeaderIcon;
    }
    if (extension == ".cs")
    {
        return m_IconTheme.CSharpIcon;
    }
    if (extension == ".oven")
    {
        return m_IconTheme.SceneIcon;
    }
    return m_IconTheme.DefaultIcon;
}

UIEvents::ClickEvents ContentBrowserPanel::DrawFileItem(const DirectoryEntry& p)
{
    const std::string name = p.path().filename().string();
    const ImGuiStyle& style = ImGui::GetStyle();
    const ImVec2 start = ImGui::GetCursorPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const ImVec2 nameSize = ImGui::CalcTextSize(name.c_str(), nullptr, false, width);

    // One invisible block under the thumbnail and the name: both react as a single item.
    ImGui::PushID(name.c_str());
    ImGui::InvisibleButton("##File", {width, thumbnailSize + style.ItemSpacing.y + nameSize.y});
    const UIEvents::ClickEvents events = UIEvents::GetItemEvents();
    UIEvents::DragFile(p.path());
    ImGui::PopID();

    ImGui::SetCursorPos(start);
    UIUtils::CenterElement(thumbnailSize);
    RenderFileThumbnail(p);
    if (m_SelectedFile == p.path())
    {
        ImVec2 min = ImGui::GetCursorScreenPos();
        min.x += ImFloor((width - nameSize.x) * 0.5f);
        const ImVec2 max(min.x + nameSize.x, min.y + nameSize.y);
        ImGui::GetWindowDrawList()->AddRectFilled(min, max, ImGui::GetColorU32(COLOR_TEXT_SELECTED));
    }
    UIUtils::TextWrappedCentered(name);

    return events;
}

void ContentBrowserPanel::RenderFileThumbnail(const DirectoryEntry& p)
{
    const Ref<Texture2D> icon = p.is_directory() ? m_IconTheme.FolderIcon : GetFileIcon(p);
    ImGui::Image((ImTextureID)icon->GetRendererID(), {thumbnailSize, thumbnailSize}, {0, 1}, {1, 0});
}

} // namespace Oven