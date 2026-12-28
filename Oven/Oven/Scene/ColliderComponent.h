#pragma once
#include "Oven/Physics/Physics2D.h"
#include "Oven/Scene/Component.h"
namespace Oven
{
struct ColliderComponent : public Component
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

    void DescribeFields(const FieldCallback& visitField) override
    {
        // The shape comes first: it decides which geometry fields exist.
        const int currentShape = static_cast<int>(Geometry.index());
        int shape = currentShape;
        visitField("Shape", &shape);
        if (shape != currentShape)
        {
            if (shape == 0)
                Geometry = BoxGeometry2D{};
            else
                Geometry = CircleGeometry2D{};
        }

        if (auto* box = std::get_if<BoxGeometry2D>(&Geometry))
            visitField("HalfExtents", &box->HalfExtents);
        else if (auto* circle = std::get_if<CircleGeometry2D>(&Geometry))
            visitField("Radius", &circle->Radius);

        visitField("Offset", &LocalTransform.Position);
        visitField("Rotation", &LocalTransform.Rotation);
        visitField("Density", &Specs.Density);
        visitField("Friction", &Specs.Friction);
        visitField("Restitution", &Specs.Restitution);
        visitField("IsTrigger", &Specs.IsTrigger);
    }
};
} // namespace Oven