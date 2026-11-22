#include "fwpch.h"
#include "SceneCamera.h"

namespace FlyWhale
{

    SceneCamera::SceneCamera()
    {

    }

    void SceneCamera::SetPerspective(float verticalFov, float nearClip, float farClip)
    {
        m_ProjectionType = ProjectionType::Perspective;
        m_PerspectiveFOV = verticalFov;
        m_PerspectiveNear = nearClip;
        m_PerspectiveFar = farClip;

        RecalculateProjection();
    }

    void SceneCamera::SetOrthographic(float size, float nearClip, float farClip)
    {
        m_ProjectionType = ProjectionType::Orthographic;
        m_OrthographicSize = size;
        m_OrthographicNear = nearClip;
        m_OrthographicFar = farClip;

        RecalculateProjection();
    }

    void SceneCamera::SetViewportSize(uint32_t width, uint32_t height)
    {
        m_AspectRatio = (float)width / (float)height;
        RecalculateProjection();
    }

    void SceneCamera::RecalculateProjection()
    {

        switch (m_ProjectionType)
        {
            case ProjectionType::Perspective:
            {
                m_Projection = Math::Perspective(m_PerspectiveFOV, m_AspectRatio, m_PerspectiveNear, m_PerspectiveFar);
                break;
            }
            case ProjectionType::Orthographic:
            {
                float orthoLeft = -m_OrthographicSize * m_AspectRatio * 0.5f;
                float orthoRight = m_OrthographicSize * m_AspectRatio * 0.5f;
                float orthoBottom = -m_OrthographicSize * 0.5f;
                float orthoTop = m_OrthographicSize * 0.5f;

                m_Projection = Math::Orthographic(orthoLeft, orthoRight, orthoBottom, orthoTop,
                                                m_OrthographicNear, m_OrthographicFar);
                break;
            }
            default: break;
        }
    }

}