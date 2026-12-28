#pragma once
#include "Oven/Scene/Component.h"
#include "Oven/Scene/SceneCamera.h"
namespace Oven
{

enum CameraAspectRatioMode { Adaptive, Fixed };

struct CameraComponent : public Component
{
    SceneCamera Camera;
    bool IsMain = true;
    CameraAspectRatioMode AspectRatioMode = Adaptive;

    CameraComponent() = default;

    void DescribeFields(const FieldCallback& visitField) override
    {
        visitField("Camera", &Camera);
        visitField("Primary", &IsMain); // name used by existing scene files

        int aspectRatioMode = static_cast<int>(AspectRatioMode);
        visitField("AspectRatioMode", &aspectRatioMode);
        AspectRatioMode = static_cast<CameraAspectRatioMode>(aspectRatioMode);
    }
};
} // namespace Oven