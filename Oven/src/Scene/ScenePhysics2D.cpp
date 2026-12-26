#include "Oven/Scene/ScenePhysics2D.h"
#include "Oven/Scene/RigidbodyComponent.h"
#include "Oven/Scene/TransformComponent.h"
#include "Oven/Scene/ColliderComponent.h"
namespace Oven
{

static PhysicsTransform2D TransformToPhysicsTransform(const TransformComponent& transform)
{ return {{transform.Translation.x, transform.Translation.y}, transform.Rotation.z}; }

void ScenePhysics2D::OnRigidbodyAdded(const Entity& entity)
{
    if (entity.HasComponent<RigidbodyComponent>() && entity.HasComponent<TransformComponent>())
    {
        const TransformComponent& transform = entity.GetComponent<TransformComponent>();
        RigidbodyComponent& rigidbody = entity.GetComponent<RigidbodyComponent>();

        BodyHandle2D body = GetOrCreateBodyHandle(entity);
        body.SetSpecs(rigidbody.Specs);
        body.SetTransform(TransformToPhysicsTransform(transform));
        rigidbody.Handle = body;
    }
}

void ScenePhysics2D::OnColliderAdded(const Entity& entity)
{
    if (entity.HasComponent<TransformComponent>() && entity.HasComponent<ColliderComponent>())
    {
        auto& transform = entity.GetComponent<TransformComponent>();
        auto& collider = entity.GetComponent<ColliderComponent>();

        PhysicsTransform2D local = collider.LocalTransform;
        local.Position *= glm::vec2(transform.Scale);

        BodyHandle2D bodyHandle = GetOrCreateBodyHandle(entity);
        collider.Handle = m_PhysicsBackend->AddCollider(
            bodyHandle, Scaled(collider.Geometry, glm::vec2(transform.Scale)), local, collider.Specs
        );
        m_ColliderToEntity[collider.Handle.GetId()] = entity;
    }
}

void ScenePhysics2D::Update(float deltaTime)
{
    m_PhysicsBackend->Step(deltaTime);

    auto view = m_Scene->Reg().view<TransformComponent, RigidbodyComponent>();
    for (auto entity : view) // updates explicit rigidbodies
    {
        auto [transform, rigidbody] = view.get<TransformComponent, RigidbodyComponent>(entity);
        if (!rigidbody.Handle.IsValid())
            continue;

        const PhysicsTransform2D body = rigidbody.Handle.GetTransform();
        transform.Translation.x = body.Position.x;
        transform.Translation.y = body.Position.y;
        transform.Rotation.z = body.Rotation;
    }
}

bool ScenePhysics2D::GetBodyHandle(const Entity& entity, BodyHandle2D& out)
{
    if (m_EntityToBody.find(entity) != m_EntityToBody.end())
    {
        out = m_EntityToBody[entity];
        return true;
    }
    return false;
}

BodyHandle2D ScenePhysics2D::GetOrCreateBodyHandle(const Entity& entity)
{
    BodyHandle2D handle;
    if (!GetBodyHandle(entity, handle))
    {
        // add implicit body
        handle = m_PhysicsBackend->AddBody(TransformToPhysicsTransform(entity.GetComponent<TransformComponent>()));
        handle.SetType(BodyType2D::Static);
        m_EntityToBody[entity] = handle;
        m_BodyToEntity[handle.GetId()] = entity;
    }
    return handle;
}

} // namespace Oven
