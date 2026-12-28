#pragma once
#include "Oven/Scene/Component.h"
namespace Oven
{
struct NameComponent : public Component
{
    std::string Name;

    NameComponent() = default;
    NameComponent(const std::string& name) : Name(name) {}

    void DescribeFields(const FieldCallback& visitField) override { visitField("Name", &Name); }
};
} // namespace Oven