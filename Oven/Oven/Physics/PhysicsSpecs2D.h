#pragma once
#include <cstdint>

namespace Oven
{
enum class BodyType2D : uint8_t { Static, Kinematic, Dynamic };

struct BodySpecs2D
{
    BodyType2D Type = BodyType2D::Dynamic;
    float LinearDamping = 0.0f;
    float AngularDamping = 0.0f;
    float GravityScale = 1.0f;
    bool FixedRotation = false;
};

struct ColliderSpecs2D
{
    float Density = 1.0f;
    float Friction = 0.6f;
    float Restitution = 0.0f;
    bool IsTrigger = false;
};
} // namespace Oven
