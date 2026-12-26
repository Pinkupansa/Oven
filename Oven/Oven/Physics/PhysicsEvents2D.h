#pragma once
#include "Oven/Physics/ColliderHandle2D.h"
#include <glm/vec2.hpp>
#include <vector>

namespace Oven
{
struct ContactBeginEvent2D
{
    ColliderHandle2D First;
    ColliderHandle2D Second;
    glm::vec2 Normal = {0.0f, 0.0f}; // from First to Second
    glm::vec2 Point = {0.0f, 0.0f};
};

// The colliders may already be destroyed: check IsValid() before using them.
struct ContactEndEvent2D
{
    ColliderHandle2D First;
    ColliderHandle2D Second;
};

struct TriggerEvent2D
{
    ColliderHandle2D Trigger;
    ColliderHandle2D Visitor;
};

// Valid until the next Step.
struct PhysicsEvents2D
{
    std::vector<ContactBeginEvent2D> ContactBegin;
    std::vector<ContactEndEvent2D> ContactEnd;
    std::vector<TriggerEvent2D> TriggerBegin;
    std::vector<TriggerEvent2D> TriggerEnd;
};
} // namespace Oven
