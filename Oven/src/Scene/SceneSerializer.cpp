#include <fstream>

#include <yaml-cpp/yaml.h>

#include "Oven/ovenpch.h"
#include "Oven/Scene/SceneSerializer.h"
#include "Oven/Scene/Entity.h"
#include "Oven/Scene/Components.h"
#include "Oven/Scene/Describable.h"
template <typename T>
concept SerializableObject = requires(T& object) { object.Describe([](char* name, auto& value) {}); };

namespace YAML
{

// Extra yaml read functions
template <> struct convert<glm::vec2>
{
    static Node encode(const glm::vec2& rhs)
    {
        Node node;
        node.push_back(rhs.x);
        node.push_back(rhs.y);
        node.SetStyle(EmitterStyle::Flow);
        return node;
    }

    static bool decode(const Node& node, glm::vec2& rhs)
    {
        if (!node.IsSequence() || node.size() != 2)
            return false;

        rhs.x = node[0].as<float>();
        rhs.y = node[1].as<float>();
        return true;
    }
};

template <> struct convert<glm::vec3>
{
    static Node encode(const glm::vec3& rhs)
    {
        Node node;
        node.push_back(rhs.x);
        node.push_back(rhs.y);
        node.push_back(rhs.z);
        node.SetStyle(EmitterStyle::Flow);
        return node;
    }

    static bool decode(const Node& node, glm::vec3& rhs)
    {
        if (!node.IsSequence() || node.size() != 3)
            return false;

        rhs.x = node[0].as<float>();
        rhs.y = node[1].as<float>();
        rhs.z = node[2].as<float>();
        return true;
    }
};

template <> struct convert<glm::vec4>
{
    static Node encode(const glm::vec4& rhs)
    {
        Node node;
        node.push_back(rhs.x);
        node.push_back(rhs.y);
        node.push_back(rhs.z);
        node.push_back(rhs.w);
        node.SetStyle(EmitterStyle::Flow);
        return node;
    }

    static bool decode(const Node& node, glm::vec4& rhs)
    {
        if (!node.IsSequence() || node.size() != 4)
            return false;

        rhs.x = node[0].as<float>();
        rhs.y = node[1].as<float>();
        rhs.z = node[2].as<float>();
        rhs.w = node[3].as<float>();
        return true;
    }
};
} // namespace YAML
namespace Oven
{

SceneSerializer::SceneSerializer(const Ref<Scene>& scene) : m_Scene(scene) {}
YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec2& v)
{
    out << YAML::Flow;
    out << YAML::BeginSeq << v.x << v.y << YAML::EndSeq;
    return out;
}
YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec3& v)
{
    out << YAML::Flow;
    out << YAML::BeginSeq << v.x << v.y << v.z << YAML::EndSeq;
    return out;
}
YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec4& v)
{
    out << YAML::Flow;
    out << YAML::BeginSeq << v.x << v.y << v.z << v.w << YAML::EndSeq;
    return out;
}

static void SerializeDescribable(YAML::Emitter& out, Describable& describable)
{
    out << YAML::BeginMap; // before the lambda
    FieldCallback SerializeField = [&](const char* name, FieldRef field) {
        out << YAML::Key << name << YAML::Value; // first line of the lambda
        std::visit(

            [&]<typename T>(T* value) {
                if constexpr (std::is_same_v<T, Describable>)
                    SerializeDescribable(out, *value); // nested object
                else
                    out << *value; // bool, int, float, string, vec2...
            },
            field
        );
    };

    describable.DescribeFields(SerializeField);
    out << YAML::EndMap; // after DescribeFields
}

static void SerializeEntity(YAML::Emitter& out, entt::registry& registry, Entity& entity)
{
    OVEN_CORE_ASSERT(entity.HasComponent<IDComponent>(), "Entity does not have UUID !");
    out << YAML::BeginMap;
    out << YAML::Key << "Entity" << YAML::Value << entity.GetUUID();

    for (auto [id, storage] : registry.storage())
    {
        const std::string name = ShortName(storage.info().name());
        if (!storage.contains(entity) || name == "IDComponent" || name == "NativeScriptComponent")
            continue;

        out << YAML::Key << name << YAML::Value;
        SerializeDescribable(out, *static_cast<Component*>(storage.value(entity)));
    }
    out << YAML::EndMap;
}

void SceneSerializer::Serialize(const std::string& filepath)
{
    YAML::Emitter out;
    out << YAML::BeginMap;
    out << YAML::Key << "Scene" << YAML::Value << "Untitled";
    out << YAML::Key << "Entities" << YAML::Value << YAML::BeginSeq;

    for (auto entHandle : m_Scene->m_Registry.view<entt::entity>())
    {
        Entity entity = {entHandle, m_Scene.get()};
        if (!entity)
            return;
        SerializeEntity(out, m_Scene->m_Registry, entity);
    }

    out << YAML::EndSeq;
    out << YAML::EndMap;
    std::ofstream fout(filepath);
    fout << out.c_str();
}

void SceneSerializer::SerializeRuntime(const std::string& filepath)
{ OVEN_CORE_ASSERT("SerializeRuntime is not implemented", false); }

// A field missing from the file keeps its default value.
static void DeserializeDescribable(const YAML::Node& node, Describable& describable)
{
    FieldCallback DeserializeField = [&](const char* name, FieldRef field) {
        const YAML::Node child = node[name];
        if (!child)
            return;

        std::visit(
            [&]<typename T>(T* value) {
                if constexpr (std::is_same_v<T, Describable>)
                    DeserializeDescribable(child, *value); // nested object
                else
                    *value = child.as<T>(); // bool, int, float, string, vec2...
            },
            field
        );
    };
    describable.DescribeFields(DeserializeField);
    describable.OnFieldsChanged();
}

static void DeserializeEntity(const YAML::Node& node, Entity& entity)
{
    entity.AddComponent<IDComponent>(UUID(node["Entity"].as<uint64_t>()));

    for (const auto& entry : node)
    {
        const std::string name = entry.first.as<std::string>();
        if (name == "Entity")
            continue;

        const auto it = Component::Registry().find(name);
        if (it == Component::Registry().end())
        {
            OVEN_CORE_WARN("Unknown component '{0}' ignored", name);
            continue;
        }

        const AddFunction addComponent = it->second;
        DeserializeDescribable(entry.second, addComponent(entity));
    }

    // The editor expects every entity to have these two.
    if (!entity.HasComponent<TransformComponent>())
        entity.AddComponent<TransformComponent>();
    if (!entity.HasComponent<NameComponent>())
        entity.AddComponent<NameComponent>("Entity");
}

bool SceneSerializer::Deserialize(const std::string& filepath)
{
    try
    {
        const YAML::Node data = YAML::LoadFile(filepath);
        if (!data["Scene"])
            return false;
        OVEN_CORE_TRACE("Deserializing scene '{0}'", data["Scene"].as<std::string>());

        for (const auto& node : data["Entities"])
        {
            Entity entity = {m_Scene->m_Registry.create(), m_Scene.get()};
            DeserializeEntity(node, entity);
        }
        return true;
    }
    catch (const YAML::Exception& error)
    {
        OVEN_CORE_ERROR("Cannot load scene '{0}': {1}", filepath, error.what());
        return false;
    }
}

bool SceneSerializer::DeserializeRuntime(const std::string& filepath)
{
    OVEN_CORE_ASSERT(false, "DeserializeRuntime is not implemented");
    return false;
}

} // namespace Oven
