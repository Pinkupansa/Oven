#include "Oven/Physics/PhysicsBackend2D.h"
#include "Oven/Core/Core.h"
#include "Oven/Core/Log.h"
#include "Oven/Platform/Crumbs2D/CrumbsBackend2D.h"
namespace Oven
{

Scope<PhysicsBackend2D> PhysicsBackend2D::Create(Engine engine)
{
    switch (engine)
    {
        case Engine::CRUMBS:
            return CreateScope<CrumbsBackend2D>();
        case Engine::NONE:
            OVEN_CORE_ASSERT(false, "PhysicsBackend2D::Engine::NONE is not supported !");
            return nullptr;
    }
    return nullptr;
}

} // namespace Oven
