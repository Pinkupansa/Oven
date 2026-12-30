#pragma once
#include "Oven/Scene/Describable.h"
#include "Oven/Physics/PhysicsTransform2D.h"
#include <variant>

namespace Oven
{
struct BoxGeometry2D : public Describable
{
    OVEN_SERIALIZE glm::vec2 HalfExtents = {0.5f, 0.5f};

    BoxGeometry2D() = default;
    explicit BoxGeometry2D(glm::vec2 halfExtents) : HalfExtents(halfExtents) {}
    void DescribeFields(const FieldCallback& visitField) override; // generated
};

struct CircleGeometry2D : public Describable
{
    OVEN_SERIALIZE float Radius = 0.5f;

    CircleGeometry2D() = default;
    explicit CircleGeometry2D(float radius) : Radius(radius) {}
    void DescribeFields(const FieldCallback& visitField) override; // generated
};

using ColliderGeometry2D = std::variant<BoxGeometry2D, CircleGeometry2D>;

static ColliderGeometry2D Scaled(const BoxGeometry2D& box, glm::vec2 scale)
{ return BoxGeometry2D{box.HalfExtents * glm::abs(scale)}; }

static ColliderGeometry2D Scaled(const CircleGeometry2D& circle, glm::vec2 scale)
{ return CircleGeometry2D{circle.Radius * std::max(std::abs(scale.x), std::abs(scale.y))}; }

static ColliderGeometry2D Scaled(const ColliderGeometry2D& geometry, glm::vec2 scale)
{
    return std::visit([scale](const auto& shape) { return Scaled(shape, scale); }, geometry);
}
} // namespace Oven
