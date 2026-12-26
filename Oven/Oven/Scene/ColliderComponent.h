#pragma once
#include "Oven/Physics/Physics2D.h"
namespace Oven
{
struct ColliderComponent
{
    ColliderHandle2D Handle;
    ColliderSpecs2D Specs;
    ColliderGeometry2D Geometry;
    PhysicsTransform2D LocalTransform;
    ColliderComponent() = default;
    ColliderComponent(
        const ColliderSpecs2D& specs, const ColliderGeometry2D& geometry, const PhysicsTransform2D& localTransform
    )
        : Specs(specs), Geometry(geometry), LocalTransform(localTransform) {};
};
} // namespace Oven