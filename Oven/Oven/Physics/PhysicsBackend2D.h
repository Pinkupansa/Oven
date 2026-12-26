#pragma once
#include "Oven/Physics/BodyHandle2D.h"
#include "Oven/Physics/ColliderGeometry2D.h"
#include "Oven/Physics/ColliderHandle2D.h"
#include "Oven/Physics/PhysicsEvents2D.h"
#include "Oven/Physics/PhysicsQueries2D.h"
#include "Oven/Physics/PhysicsSpecs2D.h"
#include "Oven/Physics/PhysicsTransform2D.h"
#include <glm/glm.hpp>
#include <optional>
#include <vector>

namespace Oven
{

class PhysicsSystem2D;

// One implementation per physics engine (Crumbs2D, Box2D...). Gameplay code uses the handles, not this class.

class PhysicsBackend2D
{
public:
    virtual ~PhysicsBackend2D() = default;
    PhysicsBackend2D(const PhysicsBackend2D&) = delete;
    PhysicsBackend2D& operator=(const PhysicsBackend2D&) = delete;

    // World
    virtual void Step(float deltaTime) = 0;
    virtual void SetGravity(glm::vec2 gravity) = 0;
    virtual glm::vec2 GetGravity() const = 0;
    virtual const PhysicsEvents2D& GetEvents() const = 0;

    // Queries. Triggers are ignored. A ray starting inside a collider does not hit it.
    virtual std::optional<RaycastHit2D> Raycast(const Ray2D& ray) = 0;
    // Sorted by fraction.
    virtual std::vector<RaycastHit2D> RaycastAll(const Ray2D& ray) = 0;

    enum class Engine { NONE = 0, CRUMBS };

    static Scope<PhysicsBackend2D> Create(Engine engine);
    /// Bodies are created from components by the physics system only.
    BodyHandle2D AddBody(const PhysicsTransform2D& transform, const BodySpecs2D& specs = {})
    { return {this, CreateBody(specs, transform)}; }
    // Colliders are created from components by the physics system only.
    ColliderHandle2D AddCollider(
        BodyHandle2D body,
        const ColliderGeometry2D& geometry,
        const PhysicsTransform2D& localTransform = {},
        const ColliderSpecs2D& specs = {}
    )
    { return {this, CreateCollider(body.GetId(), geometry, localTransform, specs)}; }

protected:
    PhysicsBackend2D() = default;

private:
    friend class BodyHandle2D;
    friend class ColliderHandle2D;

    // Implemented by each engine, called only by the handles.

    // Bodies
    virtual BodyId2D
    CreateBody(const BodySpecs2D& specs, const PhysicsTransform2D& transform, uint64_t userData = 0) = 0;
    virtual uint64_t GetBodyUserData(BodyId2D bodyId) const = 0;
    virtual void DestroyBody(BodyId2D body) = 0;
    virtual bool IsBodyValid(BodyId2D body) const = 0;

    virtual BodySpecs2D GetBodySpecs(BodyId2D body) const = 0;
    virtual void SetBodySpecs(BodyId2D body, const BodySpecs2D& specs) = 0;

    virtual PhysicsTransform2D GetBodyTransform(BodyId2D body) const = 0;
    virtual void SetBodyTransform(BodyId2D body, const PhysicsTransform2D& transform) = 0;
    virtual glm::vec2 GetLinearVelocity(BodyId2D body) const = 0;
    virtual void SetLinearVelocity(BodyId2D body, glm::vec2 velocity) = 0;
    virtual float GetAngularVelocity(BodyId2D body) const = 0;
    virtual void SetAngularVelocity(BodyId2D body, float angularVelocity) = 0;
    virtual float GetMass(BodyId2D body) const = 0;

    virtual void ApplyForce(BodyId2D body, glm::vec2 force, ForceMode mode) = 0;
    virtual void ApplyTorque(BodyId2D body, float torque, ForceMode mode) = 0;
    virtual void ApplyForceAtPoint(BodyId2D body, glm::vec2 force, glm::vec2 worldPoint, ForceMode mode) = 0;

    // Colliders
    virtual ColliderId2D CreateCollider(
        BodyId2D body,
        const ColliderGeometry2D& geometry,
        const PhysicsTransform2D& localTransform,
        const ColliderSpecs2D& specs,
        uint64_t userData = 0
    ) = 0;
    virtual uint64_t GetColliderUserData(ColliderId2D colliderId) const = 0;
    virtual void DestroyCollider(ColliderId2D collider) = 0;
    virtual bool IsColliderValid(ColliderId2D collider) const = 0;
    virtual BodyId2D GetColliderBody(ColliderId2D collider) const = 0;

    virtual ColliderSpecs2D GetColliderSpecs(ColliderId2D collider) const = 0;
    virtual void SetColliderSpecs(ColliderId2D collider, const ColliderSpecs2D& specs) = 0;
    virtual ColliderGeometry2D GetColliderGeometry(ColliderId2D collider) const = 0;
};

} // namespace Oven
