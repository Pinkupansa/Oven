#pragma once
#include "Oven/Core/UUID.h"
#include "Oven/Scene/Component.h"
namespace Oven
{
struct IDComponent : public Component
{
    OVEN_COMPONENT

    UUID ID; // the key of the entity in the scene file, not a field
    IDComponent() = default;
    IDComponent(const UUID& id) : ID(id) {};
};
} // namespace Oven
// namespace Oven
