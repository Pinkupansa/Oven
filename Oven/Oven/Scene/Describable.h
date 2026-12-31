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
struct FieldRef;
using FieldCallback = std::function<void(const char* name, FieldRef field)>;

// An object whose fields can be saved, loaded, copied...
struct Describable
{
    virtual ~Describable() = default;

    // Generated: visits the fields marked OVEN_SERIALIZE. Used by the engine, scripts only mark their fields.
    virtual void DescribeFields(const FieldCallback& visitField) = 0;
    virtual void OnFieldsChanged() {}

    // Copies the fields of an object to another one of the same type.
    static void Copy(Describable& from, Describable& to);
};

// A field seen as another type: an enum as an int, a Ref to an asset as its UUID.
template <typename T> struct ConvertedRef
{
    std::function<T()> Get;
    std::function<void(T)> Set;
};

// A std::variant seen as a Describable, defined below.
template <typename... Types> struct VariantRef;

// A reference to a field of any supported type.
//     if (field.Is<float>())
//         field = (float)field * 2.0f;
struct FieldRef
{
    std::variant<
        bool*,
        int*,
        float*,
        std::string*,
        glm::vec2*,
        glm::vec3*,
        glm::vec4*,
        Describable*,
        ConvertedRef<int>,
        ConvertedRef<UUID>,
        std::shared_ptr<Describable>>
        Field;

    template <typename T> FieldRef(T* field) : Field(field) {}

    template <typename Enum>
        requires std::is_enum_v<Enum>
    FieldRef(Enum* field)
        : Field(ConvertedRef<int>{
              [field] { return static_cast<int>(*field); },
              [field](int number) { *field = static_cast<Enum>(number); }
          })
    {
    }

    template <typename T>
        requires std::is_base_of_v<Asset, T>
    FieldRef(Ref<T>* field)
        : Field(ConvertedRef<UUID>{
              [field] { return *field ? (*field)->GetUUID() : UUID(0); },
              [field](UUID uuid) { *field = uuid == 0 ? nullptr : AssetManager::GetAsset<T>(uuid); }
          })
    {
    }

    template <typename... Types>
    FieldRef(std::variant<Types...>* field) : Field(std::make_shared<VariantRef<Types...>>(field))
    {
    }

    // Calls function with the typed address of the field. The only place that knows how each kind of field is stored.
    template <typename Function> void Visit(Function&& function) const
    {
        std::visit(
            [&]<typename T>(const T& field) {
                if constexpr (std::is_pointer_v<T>)
                    function(field);
                else if constexpr (requires { field.Get(); }) // ConvertedRef
                {
                    const auto oldValue = field.Get();
                    auto value = oldValue;
                    function(&value);
                    if (value != oldValue) // only reading must not change the field
                        field.Set(value);
                }
                else // std::variant
                    function(field.get());
            },
            Field
        );
    }

    template <typename T> bool Is() const
    {
        bool isT = false;
        Visit([&]<typename Value>(Value*) { isT = std::is_same_v<Value, T>; });
        return isT;
    }

    template <typename T> explicit operator T() const
    {
        OVEN_CORE_ASSERT(Is<T>(), "Field read as another type than its own !");
        T result{};
        Visit([&]<typename Value>(Value* value) {
            if constexpr (std::is_same_v<Value, T>)
                result = *value;
        });
        return result;
    }

    explicit operator Describable&() const
    {
        OVEN_CORE_ASSERT(Is<Describable>(), "Field read as another type than its own !");
        Describable* result = nullptr;
        Visit([&]<typename Value>(Value* value) {
            if constexpr (std::is_same_v<Value, Describable>)
                result = value;
        });
        return *result;
    }

    template <typename T> void operator=(const T& newValue)
    {
        OVEN_CORE_ASSERT(Is<T>(), "Field written as another type than its own !");
        Visit([&]<typename Value>(Value* value) {
            if constexpr (std::is_same_v<Value, T>)
                *value = newValue;
        });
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

inline void Describable::Copy(Describable& from, Describable& to)
{
    OVEN_CORE_ASSERT(typeid(from) == typeid(to), "Cannot copy between different types !");

    std::vector<FieldRef> sources;
    from.DescribeFields([&](const char*, FieldRef source) { sources.push_back(source); });

    size_t index = 0;
    to.DescribeFields([&](const char*, FieldRef target) {
        sources[index++].Visit([&]<typename S>(S* sourceValue) {
            target.Visit([&]<typename T>(T* targetValue) {
                if constexpr (!std::is_same_v<S, T>)
                    return;
                else if constexpr (std::is_same_v<T, Describable>)
                    Copy(*sourceValue, *targetValue); // nested object
                else
                    *targetValue = *sourceValue;
            });
        });
    });
    to.OnFieldsChanged();
}
} // namespace Oven
