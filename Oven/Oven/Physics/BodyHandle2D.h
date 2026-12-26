#pragma once
#include "Oven/Physics/ColliderHandle2D.h"
#include "Oven/Physics/ColliderGeometry2D.h"
#include "Oven/Physics/PhysicsSpecs2D.h"
#include "Oven/Physics/PhysicsTransform2D.h"
#include <cstdint>
#include <functional>

namespace Oven
{
class PhysicsBackend2D;
class PhysicsSystem2D;

// Opaque id produced by a physics backend. A backend never gives the value 0 to a live body.
struct BodyId2D
{
    uint64_t Value = 0;
    bool operator==(const BodyId2D&) const = default;
};

// Force: accumulated until the next step. Impulse: changes the velocity immediately.
enum class ForceMode : uint8_t { Force, Impulse };

// Non-owning reference to a body: copying it does not copy the body. Bodies and colliders are created and
// destroyed by the physics system from components, never by scripts.
class BodyHandle2D
{
public:
    BodyHandle2D() = default;
    BodyHandle2D(PhysicsBackend2D* backend, BodyId2D id) : m_Backend(backend), m_Id(id) {}

    BodyId2D GetId() const { return m_Id; }
    bool IsValid() const;

    BodySpecs2D GetSpecs() const;
    void SetSpecs(const BodySpecs2D& specs) const;
    // Change one spec and keep the others.
    void SetType(BodyType2D type) const;
    void SetLinearDamping(float damping) const;
    void SetAngularDamping(float damping) const;
    void SetGravityScale(float scale) const;
    void SetFixedRotation(bool fixedRotation) const;

    PhysicsTransform2D GetTransform() const;
    // Teleport: no collision along the way, velocity unchanged. Move kinematic bodies with velocities instead.
    void SetTransform(const PhysicsTransform2D& transform) const;
    glm::vec2 GetPosition() const;
    void SetPosition(glm::vec2 position) const;
    float GetRotation() const;
    void SetRotation(float rotation) const;

    glm::vec2 GetLinearVelocity() const;
    void SetLinearVelocity(glm::vec2 velocity) const;
    float GetAngularVelocity() const;
    void SetAngularVelocity(float angularVelocity) const;
    float GetMass() const;

    // Apply continuous forces once per physics step, not once per frame.
    void AddForce(glm::vec2 force, ForceMode mode = ForceMode::Force) const;
    void AddTorque(float torque, ForceMode mode = ForceMode::Force) const;
    void AddForceAtPoint(glm::vec2 force, glm::vec2 worldPoint, ForceMode mode = ForceMode::Force) const;

    bool operator==(const BodyHandle2D&) const = default;

private:
    void Destroy() const;

    PhysicsBackend2D* m_Backend = nullptr;
    BodyId2D m_Id;
};
} // namespace Oven

template <> struct std::hash<Oven::BodyId2D>
{
    std::size_t operator()(const Oven::BodyId2D& id) const noexcept { return std::hash<uint64_t>{}(id.Value); }
};
