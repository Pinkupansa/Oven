#pragma once
#include <filesystem>
#include <optional>
// Manages user interaction events
namespace Oven::UIEvents
{

struct ClickEvents
{
    bool Clicked = false;
    bool DoubleClicked = false;
    bool RightClicked = false;
    bool Hovered = false;
};

ClickEvents GetItemEvents();       // Returns the click events about the current item in the ImGUI state
ClickEvents GetEmptySpaceEvents(); // Returns the click events on empty space
void DragFile(const std::filesystem::path& path);
std::optional<std::filesystem::path> FileDroppedOnItem();

} // namespace Oven::UIEvents