#pragma once
#include <glm/glm.hpp>
#include "Oven/Scene/Component.h"
#include "Oven/Renderer/Texture.h"
namespace Oven
{
struct SpriteRendererComponent : public Component
{
    OVEN_COMPONENT

    OVEN_SERIALIZE glm::vec4 Color{1.0f, 1.0f, 1.0f, 1.0f};
    OVEN_SERIALIZE Ref<Texture2D> Texture; // TODO: serialize it, once assets have UUIDs
    OVEN_SERIALIZE glm::vec2 TilingFactor = {1.0f, 1.0f};
    SpriteRendererComponent() = default;
    SpriteRendererComponent(const glm::vec4& color) : Color(color) {}
};
} // namespace Oven