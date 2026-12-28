// Oven/Core/Describable.h
#pragma once
#include <functional>
#include <string>
#include <variant>
#include <glm/glm.hpp>
#include "Oven/Core/Core.h"

namespace Oven
{
class Texture2D;
struct Describable;

using FieldRef = std::variant<bool*, int*, float*, std::string*, glm::vec2*, glm::vec3*, glm::vec4*, Describable*>;
using FieldCallback = std::function<void(const char* name, FieldRef value)>;

struct Describable
{
    virtual ~Describable() = default;
    virtual void DescribeFields(const FieldCallback& visitField) = 0;
    virtual void OnFieldsChanged() {}
};
} // namespace Oven