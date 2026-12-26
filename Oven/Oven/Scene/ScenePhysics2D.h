
#pragma once
#include "Oven/Physics/Physics2D.h"
#include "Oven/Scene/Entity.h"
#include "Oven/Scene/Scene.h"
#include <unordered_map>
namespace Oven
{
class ScenePhysics2D
{

public:
    ScenePhysics2D(Scene* scene)
        : m_PhysicsBackend(PhysicsBackend2D::Create(PhysicsBackend2D::Engine::CRUMBS)), m_Scene(scene)
    { m_PhysicsBackend->SetGravity({0, -9.81f}); }

private:
    // maps from internal body and collider ids to entity. used for event callbacks.
    std::unordered_map<BodyId2D, Entity> m_BodyToEntity;
    std::unordered_map<ColliderId2D, Entity> m_ColliderToEntity;
    std::unordered_map<Entity, BodyHandle2D> m_EntityToBody;

    Scope<PhysicsBackend2D> m_PhysicsBackend;

    Scene* m_Scene;

private:
    friend class Scene;
    void OnRigidbodyAdded(const Entity& entity);
    void OnColliderAdded(const Entity& entity);
    void Update(float deltaTime);

    // finds the implicit or explicit body associated to an entity
    bool GetBodyHandle(const Entity& entity, BodyHandle2D& out);
    // finds the implicit or explicit body associated to an entity or creates a default implicit one
    BodyHandle2D GetOrCreateBodyHandle(const Entity& entity);
};
} // namespace Oven