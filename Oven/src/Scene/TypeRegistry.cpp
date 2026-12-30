#include "Oven/ovenpch.h"
#include "Oven/Scene/TypeRegistry.h"

namespace Oven
{
void RegisterOvenEngineTypes(TypeRegistry& registry); // generated

TypeRegistry& TypeRegistry::Get()
{
    static TypeRegistry s_Registry = [] {
        TypeRegistry registry;
        RegisterOvenEngineTypes(registry);
        return registry;
    }();
    return s_Registry;
}

const TypeRegistry::ComponentType* TypeRegistry::FindComponent(entt::id_type id) const
{
    for (const ComponentType& type : Components)
        if (type.Id == id)
            return &type;
    return nullptr;
}

const TypeRegistry::ComponentType* TypeRegistry::FindComponent(const std::string& name) const
{
    for (const ComponentType& type : Components)
        if (type.Name == name)
            return &type;
    return nullptr;
}
} // namespace Oven
