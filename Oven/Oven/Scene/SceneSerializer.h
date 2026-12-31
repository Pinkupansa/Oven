#pragma once
#include "Oven/Scene/Scene.h"
namespace Oven
{
class SceneSerializer
{
public:
    SceneSerializer(const Ref<Scene>& scene);

    void Serialize(const std::string& filepath);
    void SerializeRuntime(const std::string& filepath);

    bool Deserialize(const std::string& filepath);
    bool DeserializeRuntime(const std::string& filepath);

    // One entity, in the format of the scene files.
    std::string EntityToString(Entity entity);
    Entity EntityFromString(const std::string& text); // adds it to the scene, with a new UUID

private:
    Ref<Scene> m_Scene;
};
} // namespace Oven