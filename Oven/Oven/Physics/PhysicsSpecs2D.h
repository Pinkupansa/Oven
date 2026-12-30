#pragma once
#include "Oven/Scene/Describable.h"
#include <cstdint>

namespace Oven
{
enum class BodyType2D : uint8_t { Static, Kinematic, Dynamic };

struct BodySpecs2D : public Describable
{
    OVEN_SERIALIZE BodyType2D Type = BodyType2D::Dynamic;
    OVEN_SERIALIZE float LinearDamping = 0.0f;
    OVEN_SERIALIZE float AngularDamping = 0.0f;
    OVEN_SERIALIZE float GravityScale = 1.0f;
    OVEN_SERIALIZE bool FixedRotation = false;

    void DescribeFields(const FieldCallback& visitField) override; // generated
};

struct ColliderSpecs2D : public Describable
{
    OVEN_SERIALIZE float Density = 1.0f;
    OVEN_SERIALIZE float Friction = 0.6f;
    OVEN_SERIALIZE float Restitution = 0.0f;
    OVEN_SERIALIZE bool IsTrigger = false;

    void DescribeFields(const FieldCallback& visitField) override; // generated
};
} // namespace Oven
