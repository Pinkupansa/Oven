#pragma once

#include "entt.hpp"

#include "Oven/Core/Time.h"
#include "Oven/Renderer/Renderer2D.h"
#include "Oven/Core/UUID.h"
namespace Oven
{
class Entity;
class ScenePhysics2D;
class Scene
{
public:
    Scene();
    ~Scene();

    static Ref<Scene> Copy(Ref<Scene> other);
    Entity CreateEntity(const std::string& name = "");
    Entity CreateEntityWithUUID(UUID uuid, const std::string& name = "");
    Entity DuplicateEntity(Entity entity); // the copy gets its own UUID
    void DestroyEntity(Entity entity);
    Entity FindEntity(UUID uuid); // an empty Entity if the scene does not have it
    const std::vector<Entity>& GetEntities() const { return m_Entities; } // from the oldest to the newest

    void OnRuntimeStart();
    void OnRuntimeStop();
    void OnRuntimeUpdate();
    void OnEditorUpdate(Renderer2D::CameraRenderData camera);
    void OnViewportResize(uint32_t viewportWidth, uint32_t viewportHeight);
    Entity GetMainCamera();
    entt::registry& Reg() { return m_Registry; }

private:
    Entity CreateEmptyEntity(UUID uuid); // only has an IDComponent

    template <typename T> void OnComponentAdded(Entity entity);
    template <typename T> void OnComponentRemoved(Entity entity);

private:
    friend class Entity;
    friend class SceneSerializer;

    entt::registry m_Registry;
    std::vector<Entity> m_Entities; // EnTT does not keep the order when an entity is destroyed
    uint32_t m_ViewportWidth = 1, m_ViewportHeight = 1;

    // Only exists while the scene is running.
    Scope<ScenePhysics2D> m_Physics;
};

} // namespace Oven