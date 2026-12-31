#include "Oven/ovenpch.h"
#include "Oven/Scene/Scene.h"
#include "Oven/Scene/Components.h"
#include "Oven/Scene/Entity.h"
#include "Oven/Scene/NativeScript.h"
#include "Oven/Scene/ScenePhysics2D.h"
#include "Oven/Scene/TypeRegistry.h"
#include <glm/glm.hpp>

namespace Oven
{
Scene::Scene() {}

Scene::~Scene() {}

// Copies all the components to an entity of targetScene, which may already have some of them.
static void CopyComponents(Entity source, Entity target, Scene& targetScene)
{
    for (const auto& type : TypeRegistry::Get().Components)
    {
        if (!source.HasComponent(type.Id) || type.Name == "NativeScriptComponent")
            continue;

        Component& component = target.HasComponent(type.Id) ? target.GetComponent(type.Id) : target.AddComponent(type.Id);
        Describable::Copy(source.GetComponent(type.Id), component, targetScene);
    }
}

Ref<Scene> Scene::Copy(Ref<Scene> other)
{
    Ref<Scene> newScene = CreateRef<Scene>();
    newScene->m_ViewportWidth = other->m_ViewportWidth;
    newScene->m_ViewportHeight = other->m_ViewportHeight;

    auto& srcSceneRegistry = other->m_Registry;
    auto idView = srcSceneRegistry.view<IDComponent>();

    std::vector<std::pair<Entity, Entity>> entities; // in the old scene, in the new one
    for (auto it = idView.rbegin(); it != idView.rend(); ++it) // keeps the order of the entities
    {
        Entity oldE = {*it, other.get()};
        entities.emplace_back(oldE, newScene->CreateEntityWithUUID(oldE.GetUUID()));
    }

    // Once all the entities exist, since a field can refer to any of them.
    for (auto& [oldE, newE] : entities)
        CopyComponents(oldE, newE, *newScene);
    return newScene;
}

Entity Scene::CreateEntity(const std::string& name) { return CreateEntityWithUUID(UUID(), name); }

Entity Scene::CreateEntityWithUUID(UUID uuid, const std::string& name)
{
    Entity e = {m_Registry.create(), this};
    e.AddComponent<TransformComponent>();
    e.AddComponent<IDComponent>(uuid);
    auto& nameComp = e.AddComponent<NameComponent>();
    nameComp.Name = name.empty() ? "Entity" : name;
    return e;
}

Entity Scene::FindEntity(UUID uuid)
{
    for (auto [entity, id] : m_Registry.view<IDComponent>().each())
        if (id.ID == uuid)
            return {entity, this};
    return {};
}

Entity Scene::DuplicateEntity(Entity entity)
{
    Entity copy = CreateEntity();
    CopyComponents(entity, copy, *this);
    return copy;
}

void Scene::DestroyEntity(Entity entity) { m_Registry.destroy(entity); }

void Scene::OnRuntimeStart()
{
    m_Physics = CreateScope<ScenePhysics2D>(this);
    for (auto entity : m_Registry.view<RigidbodyComponent>())
        m_Physics->OnRigidbodyAdded({entity, this});
    for (auto entity : m_Registry.view<ColliderComponent>())
        m_Physics->OnColliderAdded({entity, this});
}

void Scene::OnRuntimeStop()
{
    auto view = m_Registry.view<RigidbodyComponent>();
    for (auto entity : view)
        view.get<RigidbodyComponent>(entity).Handle = {};

    auto view2 = m_Registry.view<ColliderComponent>();
    for (auto entity : view2)
        view2.get<ColliderComponent>(entity).Handle = {};

    m_Physics.reset();
}

void Scene::OnRuntimeUpdate()
{
    {
        // Run scripts
        m_Registry.view<NativeScriptComponent>().each([=](auto entity, auto& nsc) {
            if (!nsc.Instance)
            {
                nsc.Instance = nsc.Instantiate();
                nsc.Instance->m_Entity = {entity, this};
                nsc.Instance->OnCreate();
            }
            nsc.Instance->OnUpdate();
        });
    }

    if (m_Physics)
        m_Physics->Update(Time::GetDeltaTime());
    Camera* mainCamera = nullptr;
    glm::mat4 mainCamTransform;
    {
        // Change group to view
        auto view = m_Registry.view<TransformComponent, CameraComponent>();

        for (auto camEntity : view)
        {
            auto [transform, camera] = view.get<TransformComponent, CameraComponent>(camEntity);
            if (camera.IsMain)
            {
                mainCamera = &camera.Camera;
                mainCamTransform = transform.GetTransform();
                break;
            }
        }
    }

    if (mainCamera)
    {

        Renderer2D::BeginScene({mainCamera->GetProjection(), glm::inverse(mainCamTransform)});
        // Change group to view
        auto group = m_Registry.group<TransformComponent, SpriteRendererComponent>();
        for (auto entity : group)
        {

            auto [transform, sprite] = group.get<TransformComponent, SpriteRendererComponent>(entity);
            Renderer2D::DrawSprite(transform.GetTransform(), sprite, (int)entity);
        }
        Renderer2D::EndScene();
    }
}

void Scene::OnEditorUpdate(Renderer2D::CameraRenderData editorCameraRenderData)
{
    Renderer2D::BeginScene(editorCameraRenderData);

    // Change group to view
    auto group = m_Registry.group<TransformComponent, SpriteRendererComponent>();
    for (auto entity : group)
    {

        auto [transform, sprite] = group.get<TransformComponent, SpriteRendererComponent>(entity);
        Renderer2D::DrawSprite(transform.GetTransform(), sprite, (int)entity);
    }
    Renderer2D::EndScene();
}

void Scene::OnViewportResize(uint32_t viewportWidth, uint32_t viewportHeight)
{

    m_ViewportWidth = viewportWidth;
    m_ViewportHeight = viewportHeight;

    auto view = m_Registry.view<CameraComponent>();

    for (auto entity : view)
    {
        auto& cameraComponent = view.get<CameraComponent>(entity);
        if (cameraComponent.AspectRatioMode == CameraAspectRatioMode::Adaptive)
        {
            cameraComponent.Camera.SetViewportSize(viewportWidth, viewportHeight);
        }
    }
}
Entity Scene::GetMainCamera()
{

    auto view = m_Registry.view<CameraComponent>();
    for (auto entity : view)
    {
        const auto& camera = view.get<CameraComponent>(entity);
        if (camera.IsMain)
            return Entity(entity, this);
    }
    return {};
}
template <typename T> inline void Scene::OnComponentAdded(Entity entity) { static_assert(false); }
template <> void Scene::OnComponentAdded<IDComponent>(Entity entity) {}
template <> void Scene::OnComponentAdded<TransformComponent>(Entity entity) {}
template <> void Scene::OnComponentAdded<CameraComponent>(Entity entity)
{ entity.GetComponent<CameraComponent>().Camera.SetViewportSize(m_ViewportWidth, m_ViewportHeight); }
template <> void Scene::OnComponentAdded<SpriteRendererComponent>(Entity entity) {}
template <> void Scene::OnComponentAdded<NameComponent>(Entity entity) {}

template <> void Scene::OnComponentAdded<NativeScriptComponent>(Entity entity) {}
template <> void Scene::OnComponentAdded<RigidbodyComponent>(Entity entity)
{
    if (m_Physics)
        m_Physics->OnRigidbodyAdded(entity);
}
template <> void Scene::OnComponentAdded<ColliderComponent>(Entity entity)
{
    if (m_Physics)
        m_Physics->OnColliderAdded(entity);
}
template <typename T> inline void Scene::OnComponentRemoved(Entity entity) { static_assert(false); }
template <> void Scene::OnComponentRemoved<IDComponent>(Entity entity) {}
template <> void Scene::OnComponentRemoved<TransformComponent>(Entity entity) {}
template <> void Scene::OnComponentRemoved<CameraComponent>(Entity entity) {}
template <> void Scene::OnComponentRemoved<SpriteRendererComponent>(Entity entity) {}
template <> void Scene::OnComponentRemoved<NameComponent>(Entity entity) {}
template <> void Scene::OnComponentRemoved<NativeScriptComponent>(Entity entity) {}
template <> void Scene::OnComponentRemoved<RigidbodyComponent>(Entity entity) {}
template <> void Scene::OnComponentRemoved<ColliderComponent>(Entity entity) {}

} // namespace Oven