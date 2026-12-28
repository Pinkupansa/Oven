#pragma once
#include "Oven/Physics/Physics2D.h"
#include "Oven/Scene/Component.h"
namespace Oven
{
struct RigidbodyComponent : public Component
{
    BodyHandle2D Handle;
    BodySpecs2D Specs;
    RigidbodyComponent() = default;
    RigidbodyComponent(BodySpecs2D specs) : Specs(specs) {}

    void DescribeFields(const FieldCallback& visitField) override
    {
        int type = static_cast<int>(Specs.Type);
        visitField("Type", &type);
        Specs.Type = static_cast<BodyType2D>(type);

        visitField("LinearDamping", &Specs.LinearDamping);
        visitField("AngularDamping", &Specs.AngularDamping);
        visitField("GravityScale", &Specs.GravityScale);
        visitField("FixedRotation", &Specs.FixedRotation);
    }
};
} // namespace Oven