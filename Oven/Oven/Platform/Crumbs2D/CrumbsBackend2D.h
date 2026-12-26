#pragma once
#include "Oven/Physics/PhysicsBackend2D.h"
#include "Crumbs2D.h"
#include <unordered_map>

namespace Oven
{

class CrumbsBackend2D : public PhysicsBackend2D
{
private:
    Scope<Crumbs2D::World> m_World;
    PhysicsEvents2D m_Events;
    void ClearEvents();
    // Appends the events of the last world step: a frame can run several steps.
    void ConvertEvents();

public:
    CrumbsBackend2D();

    // World
    void Step(float deltaTime) override;
    void SetGravity(glm::vec2 gravity) override;
    glm::vec2 GetGravity() const override;
    const PhysicsEvents2D& GetEvents() const override;

    // Queries. Triggers are ignored. A ray starting inside a collider does not hit it.
    std::optional<RaycastHit2D> Raycast(const Ray2D& ray) override;
    // Sorted by fraction.
    std::vector<RaycastHit2D> RaycastAll(const Ray2D& ray) override;

private:
    // Bodies
    BodyId2D CreateBody(const BodySpecs2D& specs, const PhysicsTransform2D& transform, uint64_t userData = 0) override;
    uint64_t GetBodyUserData(BodyId2D bodyId) const override;
    void DestroyBody(BodyId2D body) override;
    bool IsBodyValid(BodyId2D body) const override;

    BodySpecs2D GetBodySpecs(BodyId2D body) const override;
    void SetBodySpecs(BodyId2D body, const BodySpecs2D& specs) override;

    PhysicsTransform2D GetBodyTransform(BodyId2D body) const override;
    void SetBodyTransform(BodyId2D body, const PhysicsTransform2D& transform) override;
    glm::vec2 GetLinearVelocity(BodyId2D body) const override;
    void SetLinearVelocity(BodyId2D body, glm::vec2 velocity) override;
    float GetAngularVelocity(BodyId2D body) const override;
    void SetAngularVelocity(BodyId2D body, float angularVelocity) override;
    float GetMass(BodyId2D body) const override;

    void ApplyForce(BodyId2D body, glm::vec2 force, ForceMode mode) override;
    void ApplyTorque(BodyId2D body, float torque, ForceMode mode) override;
    void ApplyForceAtPoint(BodyId2D body, glm::vec2 force, glm::vec2 worldPoint, ForceMode mode) override;

    // Colliders
    ColliderId2D CreateCollider(
        BodyId2D body,
        const ColliderGeometry2D& geometry,
        const PhysicsTransform2D& localTransform,
        const ColliderSpecs2D& specs,
        uint64_t userData = 0
    ) override;

    uint64_t GetColliderUserData(ColliderId2D colliderId) const override;

    void DestroyCollider(ColliderId2D collider) override;
    bool IsColliderValid(ColliderId2D collider) const override;
    BodyId2D GetColliderBody(ColliderId2D collider) const override;

    ColliderSpecs2D GetColliderSpecs(ColliderId2D collider) const override;
    void SetColliderSpecs(ColliderId2D collider, const ColliderSpecs2D& specs) override;
    ColliderGeometry2D GetColliderGeometry(ColliderId2D collider) const override;

private:
    static constexpr int kMaxStepsPerFrame = 4;
    float m_Accumulator = 0;
};
} // namespace Oven
