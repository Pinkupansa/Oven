#include "UI/UIEvents.h"
#include <imgui.h>
#define DRAGGED_FILE_ID "CONTENT_BROWSER_ITEM"
namespace Oven::UIEvents
{

static ClickEvents GetClickEvents(bool hovered, bool hoveredBehindMenu)
{
    ClickEvents events;
    events.Hovered = hovered;
    events.Clicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    events.DoubleClicked = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
    // Works behind an open menu, so that a right click can replace this menu by another one.
    events.RightClicked = hoveredBehindMenu && ImGui::IsMouseReleased(ImGuiMouseButton_Right);
    return events;
}

ClickEvents GetItemEvents()
{
    return GetClickEvents(ImGui::IsItemHovered(), ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup));
}

ClickEvents GetEmptySpaceEvents()
{
    if (ImGui::IsAnyItemHovered())
        return {};
    return GetClickEvents(ImGui::IsWindowHovered(), ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup));
}

void DragFile(const std::filesystem::path& path)
{
    if (ImGui::BeginDragDropSource())
    {
        const auto& nativePath = path.native();
        const size_t size = (nativePath.size() + 1) * sizeof(std::filesystem::path::value_type); // with the final '\0'
        ImGui::SetDragDropPayload(DRAGGED_FILE_ID, nativePath.c_str(), size);
        ImGui::EndDragDropSource();
    }
}

std::optional<std::filesystem::path> FileDroppedOnItem()
{
    std::optional<std::filesystem::path> droppedFile;
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(DRAGGED_FILE_ID))
            droppedFile = static_cast<const std::filesystem::path::value_type*>(payload->Data);
        ImGui::EndDragDropTarget();
    }
    return droppedFile;
}

} // namespace Oven::UIEvents
