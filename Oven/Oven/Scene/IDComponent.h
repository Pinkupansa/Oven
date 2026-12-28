#pragma once
#include "Oven/Core/UUID.h"
#include "Oven/Scene/Component.h"
namespace Oven
{
struct IDComponent : public Component
{
    UUID ID;
    IDComponent() = default;
    IDComponent(const UUID& id) : ID(id) {};

    // The ID is the key of the entity in the scene file, not a field.
    void DescribeFields(const FieldCallback&) override {}
};
} // namespace Oven
// namespace Oven
