// Oven/Core/Describable.h
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <variant>
#include <vector>
#include <glm/glm.hpp>
#include "Oven/Core/Log.h"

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
class Texture2D;
struct Describable;

// An enum of any type, seen as an int.
struct EnumRef
{
    std::function<int()> Get;
    std::function<void(int)> Set;

    template <typename Enum>
        requires std::is_enum_v<Enum>
    EnumRef(Enum* field)
        : Get([field] { return static_cast<int>(*field); }),
          Set([field](int number) { *field = static_cast<Enum>(number); })
    {
    }
};

template <typename... Types> struct VariantRef;

// A reference to a field of any supported type. An enum is seen as an int, a std::variant as a Describable.
//     if (field.Is<float>())
//         field = (float)field * 2.0f;
// Reading or writing another type than the one of the field throws std::bad_variant_access.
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
        EnumRef,
        std::shared_ptr<Describable>>
        Field;

    template <typename T> FieldRef(T* field) : Field(field) {}
    template <typename... Types>
    FieldRef(std::variant<Types...>* field) : Field(std::make_shared<VariantRef<Types...>>(field))
    {
    }

    template <typename T> bool Is() const
    {
        return std::holds_alternative<T*>(Field) ||
               (std::is_same_v<T, int> && std::holds_alternative<EnumRef>(Field)) ||
               (std::is_same_v<T, Describable> && std::holds_alternative<std::shared_ptr<Describable>>(Field));
    }

    template <typename T> explicit operator T() const
    {
        if constexpr (std::is_same_v<T, int>)
            if (auto* enumRef = std::get_if<EnumRef>(&Field))
                return enumRef->Get();
        return *std::get<T*>(Field);
    }
    explicit operator Describable&() const
    {
        if (auto* variant = std::get_if<std::shared_ptr<Describable>>(&Field))
            return **variant;
        return *std::get<Describable*>(Field);
    }

    template <typename T> void operator=(const T& value)
    {
        if constexpr (std::is_same_v<T, int>)
            if (auto* enumRef = std::get_if<EnumRef>(&Field))
                return enumRef->Set(value);
        *std::get<T*>(Field) = value;
    }

    // For code that is the same for every type: calls function with the typed address of the field.
    template <typename Function> void Visit(Function&& function) const
    {
        if (auto* enumRef = std::get_if<EnumRef>(&Field)) // is this field an enum?
        {
            int value = enumRef->Get(); // read it as an int
            function(&value);           // the callback reads or changes the int
            enumRef->Set(value);        // write it back into the enum
        }
        else if (Is<Describable>())
            function(&(Describable&)*this);
        else
            std::visit(
                [&]<typename T>(T field) {
                    if constexpr (std::is_pointer_v<T>)
                        function(field);
                },
                Field
            );
    }
};

using FieldCallback = std::function<void(const char* name, FieldRef field)>;

struct Describable
{
    virtual ~Describable() = default;
    // Generated: visits the fields marked OVEN_SERIALIZE. Used by the engine, scripts only mark their fields.
    virtual void DescribeFields(const FieldCallback& visitField) = 0;
    virtual void OnFieldsChanged() {}

    // Copies the fields of an object to another one of the same type.
    static void Copy(Describable& from, Describable& to)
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
