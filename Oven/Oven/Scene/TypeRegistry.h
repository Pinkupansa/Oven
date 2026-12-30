#pragma once
#include "entt.hpp"
#include <map>
#include <string>
#include <vector>

namespace Oven
{
struct Component;
class Entity;
class NativeScript;

// Every type marked OVEN_COMPONENT or OVEN_SCRIPT. Filled by the code that generate_types.py writes.
struct TypeRegistry
{
    struct ComponentType
    {
        entt::id_type Id; // changes if the class is renamed: files must contain the name
        std::string Name;
        Component& (*Add)(Entity);
    };
    using CreateScriptFunction = NativeScript* (*)();

    std::vector<ComponentType> Components;
    std::map<std::string, CreateScriptFunction> Scripts;

    static TypeRegistry& Get();

    // Both return nullptr if the type is not registered.
    const ComponentType* FindComponent(entt::id_type id) const;
    const ComponentType* FindComponent(const std::string& name) const;
};
} // namespace Oven
