#pragma once
#include <unordered_map>
#include <string>
#include "Oven/Scene/Describable.h"

#include "entt.hpp"
namespace Oven
{
struct Component;
class Entity;
using AddFunction = Component& (*)(Entity);

inline std::string ShortName(std::string_view name) // "Oven::X" -> "X"
{ return std::string(name.substr(name.rfind(':') + 1)); }

struct Component : public Describable
{
    static std::unordered_map<std::string, AddFunction>& Registry()
    {
        static std::unordered_map<std::string, AddFunction> s_Registry;
        return s_Registry;
    }
    template <typename T> static Component& AddComponentAsBase(auto entity)
    {
        return entity.template AddComponent<T>();
    } // auto because Entity is incomplete here, so this will be checked on the second read of the template, when Entity
      // is known

    template <typename T> static bool RegisterComponent()
    {

        Registry()[ShortName(entt::type_name<T>::value())] = AddComponentAsBase<T>;
        return true;
    }
    template <typename T> inline const static bool Registered = RegisterComponent<T>();
};

} // namespace Oven