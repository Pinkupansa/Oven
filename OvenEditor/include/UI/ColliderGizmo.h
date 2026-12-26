#pragma once
#include "Oven.h"
#include "Oven/Scene/ColliderComponent.h"
#include "Oven/Scene/TransformComponent.h"
#include <glm/glm.hpp>
#include <optional>

namespace Oven
{
// Outline and handles to edit a collider in a viewport: corners and edges of a box, radius of a circle, center.
class ColliderGizmo
{
public:
    struct Viewport
    {
        glm::mat4 View;
        glm::mat4 Projection;
        glm::vec2 Min; // top left corner, in screen space
        glm::vec2 Size;
    };

    // Must be called inside the ImGui window of the viewport. Returns true while a handle is being dragged.
    bool OnImGuiRender(
        const Viewport& viewport, const TransformComponent& transform, ColliderComponent& collider, bool snap
    );

private:
    // Lengths are in world units: the entity scale is applied. Center and mouse are in the frame of the body.
    struct Drag
    {
        int Handle;
        glm::vec2 StartMouse;
        glm::vec2 StartCenter;
        glm::vec2 StartExtents;
    };
    std::optional<Drag> m_Drag;
};
} // namespace Oven
