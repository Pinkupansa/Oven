#pragma once
#include "Oven/Scene/Describable.h"

namespace Oven
{
// The derived structs must contain OVEN_COMPONENT.
struct Component : public Describable
{
};
} // namespace Oven
