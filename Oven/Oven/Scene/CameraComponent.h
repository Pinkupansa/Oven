#pragma once
#include "Oven/Scene/Component.h"
#include "Oven/Scene/SceneCamera.h"
namespace Oven
{

enum CameraAspectRatioMode { Adaptive, Fixed };

struct CameraComponent : public Component
{
    OVEN_COMPONENT

    OVEN_SERIALIZE SceneCamera Camera;
    OVEN_SERIALIZE_AS(Primary) bool IsMain = true;
    OVEN_SERIALIZE CameraAspectRatioMode AspectRatioMode = Adaptive;

    CameraComponent() = default;
};
} // namespace Oven