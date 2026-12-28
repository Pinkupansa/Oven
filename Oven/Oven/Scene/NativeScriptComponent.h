#pragma once
#include "Oven/Scene/Component.h"
namespace Oven
{
class NativeScript;
struct NativeScriptComponent : public Component
{
    NativeScript* Instance = nullptr;

    NativeScript* (*Instantiate)(); // type instanciation on scene play
    void (*DestroyInstance)(NativeScriptComponent*);

    void DescribeFields(const FieldCallback&) override {}

    template <typename T> void Bind()
    {
        Instantiate = []() { return static_cast<NativeScript*>(new T()); };
        DestroyInstance = [](NativeScriptComponent* nsc) {
            delete nsc->Instance;
            nsc->Instance = nullptr;
        };
    }
};

} // namespace Oven