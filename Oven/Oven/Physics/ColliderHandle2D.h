#pragma once
#include "Oven/Physics/ColliderGeometry2D.h"
#include "Oven/Physics/PhysicsSpecs2D.h"
#include <cstdint>
#include <functional>

namespace Oven
{
class PhysicsBackend2D;
class PhysicsSystem2D;
class BodyHandle2D;

// Opaque id produced by a physics backend.
struct ColliderId2D
{
    uint64_t Value = 0;
    bool operator==(const ColliderId2D&) const = default;
};

// Non-owning reference to a collider
class ColliderHandle2D
{
public:
    ColliderHandle2D() = default;
    ColliderHandle2D(PhysicsBackend2D* backend, ColliderId2D id) : m_Backend(backend), m_Id(id) {}

    ColliderId2D GetId() const { return m_Id; }
    bool IsValid() const;
    BodyHandle2D GetBody() const;

    ColliderSpecs2D GetSpecs() const;
    void SetSpecs(const ColliderSpecs2D& specs) const;
    // Change one spec and keep the others.
    void SetDensity(float density) const;
    void SetFriction(float friction) const;
    void SetRestitution(float restitution) const;
    void SetIsTrigger(bool isTrigger) const;

    ColliderGeometry2D GetGeometry() const;

    bool operator==(const ColliderHandle2D&) const = default;

private:
    friend class PhysicsSystem2D;

    void Destroy() const;

    PhysicsBackend2D* m_Backend = nullptr;
    ColliderId2D m_Id;
};
} // namespace Oven

template <> struct std::hash<Oven::ColliderId2D>
{
    std::size_t operator()(const Oven::ColliderId2D& id) const noexcept { return std::hash<uint64_t>{}(id.Value); }
};
