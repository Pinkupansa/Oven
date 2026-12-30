#pragma once

#include "Oven/Renderer/Camera.h"
#include "Oven/Scene/Describable.h"

namespace Oven
{
class SceneCamera : public Camera, public Describable
{
public:
    enum class ProjectionType { Perspective = 0, Orthographic = 1 };

public:
    SceneCamera();

    ProjectionType GetProjectionType() const { return m_ProjectionType; }
    void SetProjectionType(ProjectionType type) { m_ProjectionType = type, RecalculateProjection(); }

    void SetOrthographicProperties(float size, float nearClip, float farClip);
    void SetPerspectiveProperties(float verticalFOV, float nearClip, float farClip);

    float GetPerspectiveVerticalFOV() const { return m_PerspectiveFOV; }
    void SetPerspectiveVerticalFOV(float fov) { m_PerspectiveFOV = fov, RecalculateProjection(); }
    float GetPerspectiveNearClip() const { return m_PerspectiveNear; }
    void SetPerspectiveNearClip(float nearClip) { m_PerspectiveNear = nearClip, RecalculateProjection(); }
    float GetPerspectiveFarClip() const { return m_PerspectiveFar; }
    void SetPerspectiveFarClip(float farClip) { m_PerspectiveFar = farClip, RecalculateProjection(); }

    float GetOrthographicSize() const { return m_OrthographicSize; }
    void SetOrthographicSize(float size) { m_OrthographicSize = size, RecalculateProjection(); }
    float GetOrthographicNearClip() const { return m_OrthographicNear; }
    void SetOrthographicNearClip(float nearClip) { m_OrthographicNear = nearClip, RecalculateProjection(); }
    float GetOrthographicFarClip() const { return m_OrthographicFar; }
    void SetOrthographicFarClip(float farClip) { m_OrthographicFar = farClip, RecalculateProjection(); }

    void SetViewportSize(uint32_t width, uint32_t height);

    void DescribeFields(const FieldCallback& visitField) override; // generated
    void OnFieldsChanged() override { RecalculateProjection(); }

private:
    void RecalculateProjection();

private:
    OVEN_SERIALIZE ProjectionType m_ProjectionType = ProjectionType::Orthographic;

    OVEN_SERIALIZE float m_OrthographicSize = 10.0f;
    OVEN_SERIALIZE float m_OrthographicNear = -1.0f;
    OVEN_SERIALIZE float m_OrthographicFar = 1.0f;

    OVEN_SERIALIZE float m_PerspectiveFOV = glm::radians(45.0f);
    OVEN_SERIALIZE float m_PerspectiveNear = 0.01f;
    OVEN_SERIALIZE float m_PerspectiveFar = 1000.0f;

    float m_AspectRatio = 16.0f / 9.0f;
};
} // namespace Oven
