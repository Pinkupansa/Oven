#pragma once
#include "Oven/Scene/Component.h"
namespace Oven
{
struct NameComponent : public Component
{
    OVEN_COMPONENT

    OVEN_SERIALIZE std::string Name;

    NameComponent() = default;
    NameComponent(const std::string& name) : Name(name) {}
};
} // namespace Oven