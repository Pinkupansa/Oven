#include "Oven/ovenpch.h"
#include "Oven/Platform/Crumbs2D/CrumbsBackend2D.h"

namespace Oven
{

namespace
{
// crumbs conversion helpers

static ColliderId2D ToId(Crumbs2D::Collider collider) { return {collider.GetId()}; }
static BodyId2D ToId(Crumbs2D::Body body) { return {body.GetId()}; }

static Crumbs2D::ColliderGeometry ToCrumbs(const BoxGeometry2D& box)
{ return Crumbs2D::ColliderGeometry::MakeBox({box.HalfExtents}); }

static Crumbs2D::ColliderGeometry ToCrumbs(const CircleGeometry2D& circle)
{ return Crumbs2D::ColliderGeometry::MakeCircle({circle.Radius}); }

static Crumbs2D::ColliderGeometry ToCrumbs(const ColliderGeometry2D& geometry)
{
    return std::visit([](const auto& shape) { return ToCrumbs(shape); }, geometry);
}

static ColliderGeometry2D FromCrumbs(const Crumbs2D::ColliderGeometry& geometry)
{
    switch (geometry.GetType())
    {
        case Crumbs2D::ShapeType::Box:
            return BoxGeometry2D{geometry.AsBox().HalfExtents};
        case Crumbs2D::ShapeType::Circle:
            return CircleGeometry2D{geometry.AsCircle().Radius};
    }
    assert(false && "Unknown Crumbs2D shape type");
    return {};
}

static PhysicsTransform2D FromCrumbs(const Crumbs2D::Transform& transform)
{ return {transform.Position, transform.Rotation}; }
} // namespace

CrumbsBackend2D::CrumbsBackend2D() : m_World(CreateScope<Crumbs2D::World>()), m_Accumulator(0) {}
void CrumbsBackend2D::Step(float deltaTime)
{
    const float stepDuration = m_World->GetSolverSettings().DeltaTime;
    m_Accumulator += deltaTime;

    ClearEvents();
    int steps = 0;
    while (m_Accumulator >= stepDuration && steps < kMaxStepsPerFrame)
    {
        m_World->Step();
        ConvertEvents();
        m_Accumulator -= stepDuration;
        ++steps;
    }
    if (steps == kMaxStepsPerFrame)
        m_Accumulator = 0.0f;
}

void CrumbsBackend2D::ClearEvents()
{
    m_Events.TriggerBegin.clear();
    m_Events.TriggerEnd.clear();
    m_Events.ContactBegin.clear();
    m_Events.ContactEnd.clear();
}

void CrumbsBackend2D::ConvertEvents()
{
    const Crumbs2D::WorldEvents& events = m_World->GetEvents();

    for (const Crumbs2D::WorldContactBeginEvent& event : events.ContactBegin)
        m_Events.ContactBegin.push_back(
            {{this, ToId(event.First)}, {this, ToId(event.Second)}, event.Normal, event.Point}
        );
    for (const Crumbs2D::WorldContactEndEvent& event : events.ContactEnd)
        m_Events.ContactEnd.push_back({{this, ToId(event.First)}, {this, ToId(event.Second)}});
    for (const Crumbs2D::WorldTriggerBeginEvent& event : events.TriggerBegin)
        m_Events.TriggerBegin.push_back({{this, ToId(event.Trigger)}, {this, ToId(event.Visitor)}});
    for (const Crumbs2D::WorldTriggerEndEvent& event : events.TriggerEnd)
        m_Events.TriggerEnd.push_back({{this, ToId(event.Trigger)}, {this, ToId(event.Visitor)}});
}

void CrumbsBackend2D::SetGravity(glm::vec2 gravity) { m_World->PhysicsSettings.Gravity = gravity; }

glm::vec2 CrumbsBackend2D::GetGravity() const { return m_World->PhysicsSettings.Gravity; }

const PhysicsEvents2D& CrumbsBackend2D::GetEvents() const { return m_Events; }

std::optional<RaycastHit2D> CrumbsBackend2D::Raycast(const Ray2D& ray)
{
    std::optional<RaycastHit2D> hit;
    const auto crumbsHit = m_World->Raycast({ray.origin, ray.dir, ray.length});
    if (crumbsHit.has_value())
    {
        hit.emplace();
        hit.value().Collider = {this, ToId(crumbsHit.value().HitCollider)};
        hit.value().Point = crumbsHit.value().ContactPoint;
        hit.value().Normal = crumbsHit.value().Normal;
    }
    return hit;
}

std::vector<RaycastHit2D> CrumbsBackend2D::RaycastAll(const Ray2D& ray)
{
    std::vector<RaycastHit2D> hits;
    for (auto crumbsHit : m_World->RaycastAll({ray.origin, ray.dir, ray.length}))
    {
        RaycastHit2D hit = {{this, ToId(crumbsHit.HitCollider)}, crumbsHit.ContactPoint, crumbsHit.Normal};
        hits.push_back(hit);
    }
    return hits;
}

BodyId2D CrumbsBackend2D::CreateBody(const BodySpecs2D& specs, const PhysicsTransform2D& transform, uint64_t userData)
{
    Crumbs2D::Body body = m_World->CreateBody();
    BodyId2D id = ToId(body);
    SetBodySpecs(id, specs);
    SetBodyTransform(id, transform);
    return id;
}

uint64_t CrumbsBackend2D::GetBodyUserData(BodyId2D bodyId) const
{
    OVEN_ASSERT(false, "Body user data is not supported in Crumbs2D !");
    return 0;
}

void CrumbsBackend2D::DestroyBody(BodyId2D bodyId) { m_World->DeleteBody(m_World->GetBody(bodyId.Value)); }

bool CrumbsBackend2D::IsBodyValid(BodyId2D bodyId) const { return m_World->GetBody(bodyId.Value).IsValid(); }

BodySpecs2D CrumbsBackend2D::GetBodySpecs(BodyId2D bodyId) const
{
    Crumbs2D::Body body = m_World->GetBody(bodyId.Value);

    BodySpecs2D specs;
    specs.Type = body.IsStatic() ? BodyType2D::Static : BodyType2D::Dynamic;
    specs.LinearDamping = body.GetLinearDrag();
    specs.AngularDamping = body.GetAngularDrag();
    return specs;
}

void CrumbsBackend2D::SetBodySpecs(BodyId2D bodyId, const BodySpecs2D& specs)
{
    Crumbs2D::Body body = m_World->GetBody(bodyId.Value);

    body.SetIsStatic(specs.Type == BodyType2D::Static);
    body.SetLinearDrag(specs.LinearDamping);
    body.SetAngularDrag(specs.AngularDamping);

    if (specs.GravityScale != 1.0f)
    {
        OVEN_WARN("Gravity scale is not supported yet !");
    }

    if (specs.FixedRotation)
    {
        OVEN_WARN("Fixed rotation is not supported yet !");
    }
}

PhysicsTransform2D CrumbsBackend2D::GetBodyTransform(BodyId2D bodyId) const
{
    Crumbs2D::Body body = m_World->GetBody(bodyId.Value);
    return {body.GetPosition(), body.GetRotation()};
}

void CrumbsBackend2D::SetBodyTransform(BodyId2D bodyId, const PhysicsTransform2D& transform)
{
    Crumbs2D::Body body = m_World->GetBody(bodyId.Value);
    body.SetPosition(transform.Position);
    body.SetRotation(transform.Rotation);
}

glm::vec2 CrumbsBackend2D::GetLinearVelocity(BodyId2D bodyId) const
{ return m_World->GetBody(bodyId.Value).GetVelocity(); }

void CrumbsBackend2D::SetLinearVelocity(BodyId2D bodyId, glm::vec2 velocity)
{ m_World->GetBody(bodyId.Value).SetVelocity(velocity); }

float CrumbsBackend2D::GetAngularVelocity(BodyId2D bodyId) const
{ return m_World->GetBody(bodyId.Value).GetAngularVelocity(); }

void CrumbsBackend2D::SetAngularVelocity(BodyId2D bodyId, float angularVelocity)
{ m_World->GetBody(bodyId.Value).SetAngularVelocity(angularVelocity); }

float CrumbsBackend2D::GetMass(BodyId2D bodyId) const { return m_World->GetBody(bodyId.Value).GetMass(); }

void CrumbsBackend2D::ApplyForce(BodyId2D bodyId, glm::vec2 force, ForceMode mode)

{
    switch (mode)
    {
        case ForceMode::Impulse: {
            m_World->GetBody(bodyId.Value).AddImpulse(force);
            return;
        }
        case ForceMode::Force: {
            m_World->GetBody(bodyId.Value).AddForce(force);
            return;
        }
    }
}

void CrumbsBackend2D::ApplyTorque(BodyId2D bodyId, float torque, ForceMode mode)
{
    switch (mode)
    {
        case ForceMode::Impulse: {
            m_World->GetBody(bodyId.Value).AddAngularImpulse(torque);
            return;
        }
        case ForceMode::Force: {
            m_World->GetBody(bodyId.Value).AddTorque(torque);
            return;
        }
    }
}

void CrumbsBackend2D::ApplyForceAtPoint(BodyId2D bodyId, glm::vec2 force, glm::vec2 worldPoint, ForceMode mode)
{
    switch (mode)
    {
        case ForceMode::Impulse: {
            m_World->GetBody(bodyId.Value).AddImpulseAtPoint(force, worldPoint);
            return;
        }
        case ForceMode::Force: {
            m_World->GetBody(bodyId.Value).AddForceAtPoint(force, worldPoint);
            return;
        }
    }
}

ColliderId2D CrumbsBackend2D::CreateCollider(
    BodyId2D bodyId,
    const ColliderGeometry2D& geometry,
    const PhysicsTransform2D& localTransform,
    const ColliderSpecs2D& specs,
    uint64_t userData
)
{
    Crumbs2D::Body body = m_World->GetBody(bodyId.Value);
    Crumbs2D::Collider collider =
        body.AddCollider(ToCrumbs(geometry), {localTransform.Position, localTransform.Rotation});
    SetColliderSpecs(ToId(collider), specs);
    if (userData)
        OVEN_WARN("Collider user data not supported in Crumbs2D!");

    return ToId(collider);
}

void CrumbsBackend2D::DestroyCollider(ColliderId2D colliderId)
{
    Crumbs2D::Collider collider = m_World->GetCollider(colliderId.Value);
    collider.GetBody().DeleteCollider(collider);
}

bool CrumbsBackend2D::IsColliderValid(ColliderId2D colliderId) const
{ return m_World->GetCollider(colliderId.Value).IsValid(); }

uint64_t CrumbsBackend2D::GetColliderUserData(ColliderId2D collider) const
{
    OVEN_ASSERT(false, "Collider user data not supported in Crumbs2D !");
    return 0;
}

BodyId2D CrumbsBackend2D::GetColliderBody(ColliderId2D colliderId) const
{ return ToId(m_World->GetCollider(colliderId.Value).GetBody()); }

ColliderSpecs2D CrumbsBackend2D::GetColliderSpecs(ColliderId2D colliderId) const
{
    Crumbs2D::Collider collider = m_World->GetCollider(colliderId.Value);

    ColliderSpecs2D specs;
    specs.Friction = collider.GetFrictionCoefficient();
    specs.Restitution = collider.GetBounciness();
    specs.IsTrigger = collider.GetIsTrigger();
    return specs;
}

void CrumbsBackend2D::SetColliderSpecs(ColliderId2D colliderId, const ColliderSpecs2D& specs)
{

    Crumbs2D::Collider collider = m_World->GetCollider(colliderId.Value);

    if (specs.Density != 1.0f)
    {
        OVEN_WARN("Density not supported in Crumbs2D !");
    }
    collider.SetFrictionCoefficient(specs.Friction);
    collider.SetBounciness(specs.Restitution);
    collider.SetIsTrigger(specs.IsTrigger);
}

ColliderGeometry2D CrumbsBackend2D::GetColliderGeometry(ColliderId2D colliderId) const
{ return FromCrumbs(m_World->GetCollider(colliderId.Value).GetGeometry()); }

} // namespace Oven
