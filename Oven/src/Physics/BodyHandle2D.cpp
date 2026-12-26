#include "Oven/ovenpch.h"
#include "Oven/Physics/BodyHandle2D.h"
#include "Oven/Physics/PhysicsBackend2D.h"

namespace Oven
{
bool BodyHandle2D::IsValid() const { return m_Backend && m_Backend->IsBodyValid(m_Id); }
void BodyHandle2D::Destroy() const { m_Backend->DestroyBody(m_Id); }

BodySpecs2D BodyHandle2D::GetSpecs() const { return m_Backend->GetBodySpecs(m_Id); }
void BodyHandle2D::SetSpecs(const BodySpecs2D& specs) const { m_Backend->SetBodySpecs(m_Id, specs); }

void BodyHandle2D::SetType(BodyType2D type) const
{
    BodySpecs2D specs = GetSpecs();
    specs.Type = type;
    SetSpecs(specs);
}

void BodyHandle2D::SetLinearDamping(float damping) const
{
    BodySpecs2D specs = GetSpecs();
    specs.LinearDamping = damping;
    SetSpecs(specs);
}

void BodyHandle2D::SetAngularDamping(float damping) const
{
    BodySpecs2D specs = GetSpecs();
    specs.AngularDamping = damping;
    SetSpecs(specs);
}

void BodyHandle2D::SetGravityScale(float scale) const
{
    BodySpecs2D specs = GetSpecs();
    specs.GravityScale = scale;
    SetSpecs(specs);
}

void BodyHandle2D::SetFixedRotation(bool fixedRotation) const
{
    BodySpecs2D specs = GetSpecs();
    specs.FixedRotation = fixedRotation;
    SetSpecs(specs);
}

PhysicsTransform2D BodyHandle2D::GetTransform() const { return m_Backend->GetBodyTransform(m_Id); }
void BodyHandle2D::SetTransform(const PhysicsTransform2D& transform) const
{ m_Backend->SetBodyTransform(m_Id, transform); }
glm::vec2 BodyHandle2D::GetPosition() const { return GetTransform().Position; }
void BodyHandle2D::SetPosition(glm::vec2 position) const { SetTransform({position, GetTransform().Rotation}); }
float BodyHandle2D::GetRotation() const { return GetTransform().Rotation; }
void BodyHandle2D::SetRotation(float rotation) const { SetTransform({GetTransform().Position, rotation}); }

glm::vec2 BodyHandle2D::GetLinearVelocity() const { return m_Backend->GetLinearVelocity(m_Id); }
void BodyHandle2D::SetLinearVelocity(glm::vec2 velocity) const { m_Backend->SetLinearVelocity(m_Id, velocity); }
float BodyHandle2D::GetAngularVelocity() const { return m_Backend->GetAngularVelocity(m_Id); }
void BodyHandle2D::SetAngularVelocity(float angularVelocity) const
{ m_Backend->SetAngularVelocity(m_Id, angularVelocity); }
float BodyHandle2D::GetMass() const { return m_Backend->GetMass(m_Id); }

void BodyHandle2D::AddForce(glm::vec2 force, ForceMode mode) const { m_Backend->ApplyForce(m_Id, force, mode); }
void BodyHandle2D::AddTorque(float torque, ForceMode mode) const { m_Backend->ApplyTorque(m_Id, torque, mode); }
void BodyHandle2D::AddForceAtPoint(glm::vec2 force, glm::vec2 worldPoint, ForceMode mode) const
{ m_Backend->ApplyForceAtPoint(m_Id, force, worldPoint, mode); }
} // namespace Oven
