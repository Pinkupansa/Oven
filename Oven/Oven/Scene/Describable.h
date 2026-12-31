#pragma once
#include "Oven/Core/Log.h"
#include "Oven/Scene/AssetManager.h"

#include <glm/glm.hpp>

#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <variant>
#include <vector>

// Read by tools/generate_types.py, which writes the body of DescribeFields.
// OVEN_COMPONENT and OVEN_SCRIPT go inside the class and register it, OVEN_SERIALIZE goes before a field.
// OVEN_SERIALIZE_AS(Name) saves the field under another name than the one of the variable.
// There is no access specifier in them: it would apply to the members that follow.
#define OVEN_COMPONENT void DescribeFields(const ::Oven::FieldCallback& visitField) override;
#define OVEN_SCRIPT void DescribeFields(const ::Oven::FieldCallback& visitField) override;
#define OVEN_SERIALIZE
#define OVEN_SERIALIZE_AS(name)

namespace Oven
{
class Entity;
class Scene;
struct FieldRef;
using FieldCallback = std::function<void(const char* name, FieldRef field)>;

// An object whose fields can be saved, loaded, copied...
struct Describable
{
    virtual ~Describable() = default;

    // Generated: visits the fields marked OVEN_SERIALIZE. Used by the engine, scripts only mark their fields.
    virtual void DescribeFields(const FieldCallback& visitField) = 0;
    virtual void OnFieldsChanged() {}

    // Copies the fields of an object to another one of the same type, which belongs to the given scene.
    static void Copy(Describable& from, Describable& to, Scene& toScene);
};

// A value read and written through functions: usually the field itself, but also an enum seen as an int
// or a Ref to an asset seen as its UUID.
template <typename T> struct ValueRef
{
    std::function<T()> Get;
    std::function<void(T)> Set;
};

// A std::variant seen as a Describable, defined below.
template <typename... Types> struct VariantRef;

// A reference to a field of any supported type.
//     if (field.Is<float>())
//         field = (float)field * 2.0f;
// Reading or writing another type than the one of the field throws std::bad_variant_access.
struct FieldRef
{
    std::variant<
        ValueRef<bool>,
        ValueRef<int>,
        ValueRef<float>,
        ValueRef<std::string>,
        ValueRef<glm::vec2>,
        ValueRef<glm::vec3>,
        ValueRef<glm::vec4>,
        ValueRef<UUID>,
        ValueRef<Entity>, // saved as its UUID, by the code that knows the scene
        Ref<Describable>>
        Field;

    template <typename T> // base types : trivial get set
    FieldRef(T* field) : Field(ValueRef<T>{[field] { return *field; }, [field](T value) { *field = value; }})
    {
    }

    template <typename Enum> // enum : int conversion
        requires std::is_enum_v<Enum>
    FieldRef(Enum* field)
        : Field(
              ValueRef<int>{
                  [field] { return static_cast<int>(*field); },
                  [field](int number) { *field = static_cast<Enum>(number); }
              }
          )
    {
    }

    template <typename T>
        requires std::is_base_of_v<Asset, T> // Assets: UUID conversion
    FieldRef(Ref<T>* field)
        : Field(
              ValueRef<UUID>{
                  [field] { return *field ? (*field)->GetUUID() : UUID(0); },
                  [field](UUID uuid) {
                      const UUID oldUUID = *field ? (*field)->GetUUID() : UUID(0);
                      if (uuid != oldUUID) // setting the same UUID keeps the asset, even if it has none
                          *field = uuid == 0 ? nullptr : AssetManager::GetAsset<T>(uuid);
                  }
              }
          )
    {
    }

    template <typename T>
        requires std::is_base_of_v<Describable, T>
    FieldRef(T* field) : Field(Ref<Describable>(Ref<void>(), field)) // does not own the field
    {
    }

    template <typename... Types>
    FieldRef(std::variant<Types...>* field) : Field(std::make_shared<VariantRef<Types...>>(field))
    {
    }

    template <typename T> bool Is() const
    {
        if constexpr (std::is_same_v<T, Describable>)
            return std::holds_alternative<Ref<Describable>>(Field);
        else
            return std::holds_alternative<ValueRef<T>>(Field);
    }

    template <typename T> explicit operator T() const { return std::get<ValueRef<T>>(Field).Get(); }
    explicit operator Describable&() const { return *std::get<Ref<Describable>>(Field); }

    template <typename T> void operator=(const T& value) { std::get<ValueRef<T>>(Field).Set(value); }

    // For code that is the same for every type: calls function with the address of the value.
    template <typename Function> void Visit(Function&& function) const
    {
        std::visit(
            [&]<typename T>(const T& field) {
                if constexpr (std::is_same_v<T, Ref<Describable>>)
                    function(field.get());
                else
                {
                    auto value = field.Get();
                    function(&value);
                    field.Set(value);
                }
            },
            Field
        );
    }
};

// A std::variant, seen as a Describable: the index of its current type, then its value.
// Scenes contain that index, so new types go at the end.
template <typename... Types> struct VariantRef : public Describable
{
    std::variant<Types...>* Variant;
    int Type = 0; // not a local variable: Copy uses its address after DescribeFields

    VariantRef(std::variant<Types...>* variant) : Variant(variant) {}

    void DescribeFields(const FieldCallback& visitField) override
    {
        const int currentType = static_cast<int>(Variant->index());
        Type = currentType;
        visitField("Type", &Type);
        if (Type != currentType)
        {
            int index = 0;
            ((index++ == Type ? void(Variant->template emplace<Types>()) : void()), ...);
        }
        std::visit([&](auto& value) { visitField("Value", &value); }, *Variant);
    }
};
} // namespace Oven
