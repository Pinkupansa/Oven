#pragma once
#include "Oven/Scene/Describable.h"
#include "Oven/Scene/Entity.h"

namespace Oven
{
// The derived classes must contain OVEN_SCRIPT.
class NativeScript : public Describable
{
public:
    template <typename T> T& GetComponent() { return m_Entity.GetComponent<T>(); }

    template <typename T> T& AddComponent() { return m_Entity.AddComponent<T>(); }

protected:
    virtual void OnCreate() {}

    virtual void OnDestroy() {}

    virtual void OnUpdate() {}

private:
    Entity m_Entity;
    friend class Scene;
};
} // namespace Oven
