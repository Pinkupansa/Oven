#include "UI/ColliderGizmo.h"
#include "UI/EditorColors.h"
#include <glm/gtc/constants.hpp>
#include <imgui.h>
#include <imgui_internal.h>
#include <array>
#include <cmath>
#include <span>
#include <vector>

namespace Oven
{
namespace
{
constexpr float kHandleRadius = 5.0f;    // pixels
constexpr float kHandleHitRadius = 8.0f; // pixels
constexpr float kLineThickness = 2.0f;   // pixels
constexpr float kMinSize = 0.01f;
constexpr float kMinScale = 1e-4f;
constexpr float kSnapStep = 0.1f;
constexpr int kCircleSegments = 48;

// Side of the shape a handle moves, on each local axis. {0, 0} is the center.
// ImGui gives an overlapped click to the first handle, so corners come before edges.
constexpr std::array<glm::vec2, 9> kBoxHandles = {
    {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {0, 0}}
};
constexpr std::array<glm::vec2, 5> kCircleHandles = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {0, 0}}};

glm::vec2 Rotate(glm::vec2 v, float angle)
{
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return {c * v.x - s * v.y, s * v.x + c * v.y};
}

float Snap(float value, bool snap) { return snap ? std::round(value / kSnapStep) * kSnapStep : value; }

// Physics plane of an entity: its position and its rotation around Z, without its scale.
struct BodyPlane
{
    const ColliderGizmo::Viewport& View;
    glm::vec3 Position;
    float Rotation;

    std::optional<ImVec2> ToScreen(glm::vec2 point) const
    {
        const glm::vec2 world = glm::vec2(Position) + Rotate(point, Rotation);
        const glm::vec4 clip = View.Projection * View.View * glm::vec4(world, Position.z, 1.0f);
        if (clip.w <= 1e-3f) // behind the camera
            return std::nullopt;
        const glm::vec2 ndc = glm::vec2(clip) / clip.w;
        return ImVec2(
            View.Min.x + (ndc.x * 0.5f + 0.5f) * View.Size.x, View.Min.y + (0.5f - ndc.y * 0.5f) * View.Size.y
        );
    }

    std::optional<glm::vec2> FromScreen(ImVec2 screen) const
    {
        const glm::vec2 ndc = {
            2.0f * (screen.x - View.Min.x) / View.Size.x - 1.0f, 1.0f - 2.0f * (screen.y - View.Min.y) / View.Size.y
        };
        const glm::mat4 inverseProjection = glm::inverse(View.Projection);
        const glm::mat4 inverseView = glm::inverse(View.View);
        const auto unproject = [&](float depth) {
            const glm::vec4 camera = inverseProjection * glm::vec4(ndc, depth, 1.0f);
            return glm::vec3(inverseView * glm::vec4(glm::vec3(camera) / camera.w, 1.0f));
        };
        const glm::vec3 origin = unproject(-1.0f);
        const glm::vec3 direction = glm::normalize(unproject(1.0f) - origin);
        if (std::abs(direction.z) < 1e-4f) // plane seen edge-on
            return std::nullopt;
        const float distance = (Position.z - origin.z) / direction.z;
        if (distance < 0.0f)
            return std::nullopt;
        const glm::vec3 world = origin + direction * distance;
        return Rotate(glm::vec2(world - Position), -Rotation);
    }
};
} // namespace

bool ColliderGizmo::OnImGuiRender(
    const Viewport& viewport, const TransformComponent& transform, ColliderComponent& collider, bool snap
)
{
    const glm::vec2 scale = glm::vec2(transform.Scale);
    const glm::vec2 absScale = glm::abs(scale);
    if (absScale.x < kMinScale || absScale.y < kMinScale)
    {
        m_Drag.reset();
        return false;
    }

    const BodyPlane plane = {viewport, transform.Translation, transform.Rotation.z};
    const float rotation = collider.LocalTransform.Rotation;
    auto* box = std::get_if<BoxGeometry2D>(&collider.Geometry);
    auto* circle = std::get_if<CircleGeometry2D>(&collider.Geometry);
    const float circleScale = glm::max(absScale.x, absScale.y); // same rule as Scaled() in ColliderGeometry2D.h

    glm::vec2 center = collider.LocalTransform.Position * scale;
    glm::vec2 extents = box ? box->HalfExtents * absScale : glm::vec2(circle->Radius * circleScale);
    const std::span<const glm::vec2> handles =
        box ? std::span<const glm::vec2>(kBoxHandles) : std::span<const glm::vec2>(kCircleHandles);

    const auto toScreen = [&](glm::vec2 local) { return plane.ToScreen(center + Rotate(local, rotation)); };

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImGui::PushID("ColliderGizmo");
    ImGui::PushClipRect(
        ImVec2(viewport.Min.x, viewport.Min.y),
        ImVec2(viewport.Min.x + viewport.Size.x, viewport.Min.y + viewport.Size.y),
        true
    );

    // Interaction. ItemAdd without ItemSize: the handles must not grow the window content.
    int hoveredHandle = -1;
    int heldHandle = -1;
    for (int i = 0; i < static_cast<int>(handles.size()); ++i)
    {
        const auto position = toScreen(handles[i] * extents);
        if (!position)
            continue;
        ImRect bounds(*position, *position);
        bounds.Expand(kHandleHitRadius);
        const ImGuiID id = window->GetID(i);
        if (!ImGui::ItemAdd(bounds, id))
            continue;
        bool hovered = false;
        bool held = false;
        ImGui::ButtonBehavior(bounds, id, &hovered, &held, ImGuiButtonFlags_PressedOnClick);
        if (hovered)
            hoveredHandle = i;
        if (held)
            heldHandle = i;
    }

    const auto mouse = plane.FromScreen(ImGui::GetIO().MousePos);
    if (heldHandle < 0)
        m_Drag.reset();
    else if (mouse && (!m_Drag || m_Drag->Handle != heldHandle))
        m_Drag = Drag{heldHandle, *mouse, center, extents};

    if (m_Drag && mouse && *mouse != m_Drag->StartMouse)
    {
        const glm::vec2 side = handles[m_Drag->Handle];
        const glm::vec2 delta = *mouse - m_Drag->StartMouse;
        const glm::vec2 localDelta = Rotate(delta, -rotation);

        if (side == glm::vec2(0.0f))
        {
            center = m_Drag->StartCenter + delta;
            center = {Snap(center.x, snap), Snap(center.y, snap)};
        }
        else if (box)
        {
            // The opposite side stays in place.
            glm::vec2 offset = {0.0f, 0.0f};
            for (int axis = 0; axis < 2; ++axis)
            {
                if (side[axis] == 0.0f)
                    continue;
                const float size = 2.0f * m_Drag->StartExtents[axis] + side[axis] * localDelta[axis];
                extents[axis] = 0.5f * glm::max(Snap(size, snap), kMinSize);
                offset[axis] = side[axis] * (extents[axis] - m_Drag->StartExtents[axis]);
            }
            center = m_Drag->StartCenter + Rotate(offset, rotation);
            box->HalfExtents = extents / absScale;
        }
        else
        {
            const float radius = m_Drag->StartExtents.x + glm::dot(localDelta, side);
            extents = glm::vec2(glm::max(Snap(radius, snap), kMinSize));
            circle->Radius = extents.x / circleScale;
        }
        collider.LocalTransform.Position = center / scale;
    }

    // Drawing
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImU32 lineColor = ImGui::ColorConvertFloat4ToU32(COLOR_GOLDSRC_GREEN_BRIGHT);
    const ImU32 handleColor = ImGui::ColorConvertFloat4ToU32(COLOR_GOLDSRC_TEXT);
    const ImU32 activeColor = ImGui::ColorConvertFloat4ToU32(COLOR_GOLDSRC_AMBER);

    std::vector<glm::vec2> outline;
    if (box)
        outline = {{-extents.x, -extents.y}, {extents.x, -extents.y}, {extents.x, extents.y}, {-extents.x, extents.y}};
    else
        for (int i = 0; i < kCircleSegments; ++i)
            outline.push_back(Rotate({extents.x, 0.0f}, glm::two_pi<float>() * static_cast<float>(i) / kCircleSegments));

    for (size_t i = 0; i < outline.size(); ++i)
    {
        const auto from = toScreen(outline[i]);
        const auto to = toScreen(outline[(i + 1) % outline.size()]);
        if (from && to)
            drawList->AddLine(*from, *to, lineColor, kLineThickness);
    }

    const int activeHandle = heldHandle >= 0 ? heldHandle : hoveredHandle;
    for (int i = 0; i < static_cast<int>(handles.size()); ++i)
    {
        const auto position = toScreen(handles[i] * extents);
        if (!position)
            continue;
        drawList->AddCircleFilled(*position, kHandleRadius + 1.0f, IM_COL32_BLACK);
        drawList->AddCircleFilled(*position, kHandleRadius, i == activeHandle ? activeColor : handleColor);
    }
    if (activeHandle >= 0)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGui::PopClipRect();
    ImGui::PopID();
    return m_Drag.has_value();
}
} // namespace Oven
