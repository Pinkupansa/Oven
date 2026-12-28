#pragma once
#include <glm/glm.hpp>
#include "Oven/Scene/Component.h"
namespace Oven
{
struct SpriteRendererComponent : public Component
{
    glm::vec4 Color{1.0f, 1.0f, 1.0f, 1.0f};
    Ref<Texture2D> Texture;
    glm::vec2 TilingFactor = {1.0f, 1.0f};
    SpriteRendererComponent() = default;
    SpriteRendererComponent(const glm::vec4& color) : Color(color) {}

    void DescribeFields(const FieldCallback& visitField) override
    {
        visitField("Color", &Color);
        visitField("TilingFactor", &TilingFactor);
        // TODO: Texture, once assets have UUIDs
    }
};
} // namespace Oven