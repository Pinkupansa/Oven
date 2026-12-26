#pragma once
#include "Oven/Physics/ColliderHandle2D.h"
#include <glm/vec2.hpp>

namespace Oven
{
struct Ray2D
{
    glm::vec2 origin;
    glm::vec2 dir;
    float length;
};
struct RaycastHit2D
{
    ColliderHandle2D Collider;
    glm::vec2 Point = {0.0f, 0.0f};
    glm::vec2 Normal = {0.0f, 0.0f};
};
} // namespace Oven
