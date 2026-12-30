#pragma once
#include "Oven/Physics/Physics2D.h"
#include "Oven/Scene/Component.h"
namespace Oven
{
struct ColliderComponent : public Component
{
    OVEN_COMPONENT

    ColliderHandle2D Handle;
    OVEN_SERIALIZE ColliderSpecs2D Specs;
    OVEN_SERIALIZE ColliderGeometry2D Geometry;
    // Placement relative to the entity
    OVEN_SERIALIZE glm::vec2 Offset = {0.0f, 0.0f};
    OVEN_SERIALIZE float Rotation = 0.0f;

    ColliderComponent() = default;
    ColliderComponent(
        const ColliderSpecs2D& specs, const ColliderGeometry2D& geometry, const PhysicsTransform2D& localTransform
    )
        : Specs(specs), Geometry(geometry), Offset(localTransform.Position),
          Rotation(localTransform.Rotation) {};
};
} // namespace Oven
