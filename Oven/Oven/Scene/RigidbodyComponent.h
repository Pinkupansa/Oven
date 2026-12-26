#pragma once
#include "Oven/Physics/Physics2D.h"
namespace Oven
{
struct RigidbodyComponent
{
    BodyHandle2D Handle;
    BodySpecs2D Specs;
    RigidbodyComponent() = default;
    RigidbodyComponent(BodySpecs2D specs) : Specs(specs) {}
};
} // namespace Oven