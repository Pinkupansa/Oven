#include "Oven/ovenpch.h"
#include "Oven/Scene/Entity.h"
#include "Oven/Scene/TypeRegistry.h"
namespace Oven
{

Entity::Entity(entt::entity handle, Scene* scene) : m_EntityHandle(handle), m_Scene(scene) {}

bool Entity::HasComponent(entt::id_type id) const
{
    const auto* storage = m_Scene->m_Registry.storage(id); // nullptr if the scene never had this component
    return storage && storage->contains(m_EntityHandle);
}

Component& Entity::AddComponent(entt::id_type id)
{
    const auto* type = TypeRegistry::Get().FindComponent(id);
    OVEN_CORE_ASSERT(type, "Component type is not registered !");
    return type->Add(*this);
}

Component& Entity::GetComponent(entt::id_type id) const
{
    OVEN_CORE_ASSERT(HasComponent(id), "Entity does not have component !");
    return *static_cast<Component*>(m_Scene->m_Registry.storage(id)->value(m_EntityHandle));
}

void Entity::RemoveComponent(entt::id_type id)
{
    OVEN_CORE_ASSERT(HasComponent(id), "Entity does not have component !");
    m_Scene->m_Registry.storage(id)->remove(m_EntityHandle);
}

} // namespace Oven