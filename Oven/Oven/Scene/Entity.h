#pragma once

#include "Oven/Scene/Scene.h"
#include "entt.hpp"
#include "Oven/Scene/Component.h"
#include "Oven/Scene/IDComponent.h"
#include <functional>
#include <string>
#include <string_view>
namespace Oven
{

class Entity
{
public:
    Entity() = default;
    Entity(entt::entity handle, Scene* scene);

    template <typename T> bool HasComponent() const { return m_Scene->m_Registry.any_of<T>(m_EntityHandle); }

    template <typename T, typename... Args> T& AddComponent(Args&&... args)
    {
        OVEN_CORE_ASSERT(!HasComponent<T>(), "Entity already has component !");
        T& component = m_Scene->m_Registry.emplace<T>(m_EntityHandle, std::forward<Args>(args)...);
        m_Scene->OnComponentAdded<T>(*this);
        return component;
    }

    template <typename T> T& GetComponent() const
    {
        OVEN_CORE_ASSERT(HasComponent<T>(), "Entity does not have component !");
        return m_Scene->m_Registry.get<T>(m_EntityHandle);
    }

    template <typename T> void RemoveComponent()
    {
        OVEN_CORE_ASSERT(HasComponent<T>(), "Entity does not have component !");
        m_Scene->m_Registry.remove<T>(m_EntityHandle);
        m_Scene->OnComponentRemoved<T>(*this);
    }

    // Same as above for a type only known by its id, see TypeRegistry.
    bool HasComponent(entt::id_type id) const;
    Component& AddComponent(entt::id_type id);
    Component& GetComponent(entt::id_type id) const;
    void RemoveComponent(entt::id_type id); // does not call Scene::OnComponentRemoved

    UUID GetUUID() const { return GetComponent<IDComponent>().ID; }
    // False if there is no entity, or if it was destroyed.
    operator bool() const { return m_Scene && m_Scene->m_Registry.valid(m_EntityHandle); }

    operator std::uint32_t() const { return (uint32_t)m_EntityHandle; }
    operator entt::entity() const { return m_EntityHandle; }
    bool operator==(const Entity& other) const
    { return m_EntityHandle == other.m_EntityHandle && m_Scene == other.m_Scene; }

    bool operator!=(const Entity& other) const { return !(*this == other); }

private:
    entt::entity m_EntityHandle = entt::null;
    Scene* m_Scene = nullptr;
};

} // namespace Oven

template <> struct std::hash<Oven::Entity>
{
    std::size_t operator()(const Oven::Entity& entity) const noexcept
    { return std::hash<uint32_t>{}(static_cast<uint32_t>(entity)); }
};
