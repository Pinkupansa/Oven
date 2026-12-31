#include "Oven/ovenpch.h"
#include "Oven/Scene/Describable.h"
#include "Oven/Scene/Entity.h"

namespace Oven
{
void Describable::Copy(Describable& from, Describable& to, Scene& toScene)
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
                    Copy(*sourceValue, *targetValue, toScene); // nested object
                else if constexpr (std::is_same_v<T, Entity>)
                {
                    const T& source = *sourceValue;
                    *targetValue = source ? toScene.FindEntity(source.GetUUID()) : Entity(); // same one in toScene
                }
                else
                    *targetValue = *sourceValue;
            });
        });
    });
    to.OnFieldsChanged();
}
} // namespace Oven
