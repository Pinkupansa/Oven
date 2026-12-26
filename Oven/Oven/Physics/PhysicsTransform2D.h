#pragma once
#include <glm/vec2.hpp>

namespace Oven
{
// Rigid placement of a body in the physics plane: no scale (scale goes into collider geometry).
struct PhysicsTransform2D
{
    glm::vec2 Position = {0.0f, 0.0f};
    float Rotation = 0.0f;
};
} // namespace Oven
