
#pragma once

#include "vec3.h"
#include "ray.h"

#include <cmath>

namespace RT
{
    // Not relying on the POSIX-only M_PI macro.
    inline constexpr float kPi = 3.14159265358979323846f;

    class Camera
    {
    public:
        Camera() = default;
        Camera(const Vec3& position, float verticalFovDegrees, float aspectRatio)
            : m_Position(position), m_AspectRatio(aspectRatio)
        {
            SetFov(verticalFovDegrees);
        }

        void SetPosition(const Vec3& position)     { m_Position = position; }
        void SetAspectRatio(float aspectRatio)      { m_AspectRatio = aspectRatio; }
        void SetFov(float verticalFovDegrees)
        {
            m_HalfFovTan = std::tan(verticalFovDegrees * 0.5f * kPi / 180.0f);
        }

        [[nodiscard]] const Vec3& GetPosition() const { return m_Position; }
        [[nodiscard]] float GetFovDegrees() const
        {
            return std::atan(m_HalfFovTan) * 2.0f * 180.0f / kPi;
        }

        // u, v in [-1, 1] — screen space.
        [[nodiscard]] Ray GenerateRay(float u, float v) const
        {
            return Ray(m_Position, Vec3(u * m_AspectRatio * m_HalfFovTan, v * m_HalfFovTan, 1.0f));
        }

    private:
        Vec3  m_Position{ 0.0f, 0.0f, -5.0f };
        float m_AspectRatio = 1.3333f;
        float m_HalfFovTan  = 0.5774f; // tan(30 deg) == a 60 degree vertical FOV
    };
}
