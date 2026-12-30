#pragma once
#include "Oven/Physics/Physics2D.h"
#include "Oven/Scene/Component.h"
namespace Oven
{
struct RigidbodyComponent : public Component
{
    OVEN_COMPONENT

    BodyHandle2D Handle;
    OVEN_SERIALIZE BodySpecs2D Specs;
    RigidbodyComponent() = default;
    RigidbodyComponent(BodySpecs2D specs) : Specs(specs) {}
};
} // namespace Oven