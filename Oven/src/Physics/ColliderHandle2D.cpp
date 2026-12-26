#include "Oven/ovenpch.h"
#include "Oven/Physics/ColliderHandle2D.h"
#include "Oven/Physics/BodyHandle2D.h"
#include "Oven/Physics/PhysicsBackend2D.h"

namespace Oven
{
bool ColliderHandle2D::IsValid() const { return m_Backend && m_Backend->IsColliderValid(m_Id); }
void ColliderHandle2D::Destroy() const { m_Backend->DestroyCollider(m_Id); }
BodyHandle2D ColliderHandle2D::GetBody() const { return {m_Backend, m_Backend->GetColliderBody(m_Id)}; }

ColliderSpecs2D ColliderHandle2D::GetSpecs() const { return m_Backend->GetColliderSpecs(m_Id); }
void ColliderHandle2D::SetSpecs(const ColliderSpecs2D& specs) const { m_Backend->SetColliderSpecs(m_Id, specs); }

void ColliderHandle2D::SetDensity(float density) const
{
    ColliderSpecs2D specs = GetSpecs();
    specs.Density = density;
    SetSpecs(specs);
}

void ColliderHandle2D::SetFriction(float friction) const
{
    ColliderSpecs2D specs = GetSpecs();
    specs.Friction = friction;
    SetSpecs(specs);
}

void ColliderHandle2D::SetRestitution(float restitution) const
{
    ColliderSpecs2D specs = GetSpecs();
    specs.Restitution = restitution;
    SetSpecs(specs);
}

void ColliderHandle2D::SetIsTrigger(bool isTrigger) const
{
    ColliderSpecs2D specs = GetSpecs();
    specs.IsTrigger = isTrigger;
    SetSpecs(specs);
}

ColliderGeometry2D ColliderHandle2D::GetGeometry() const { return m_Backend->GetColliderGeometry(m_Id); }
} // namespace Oven
