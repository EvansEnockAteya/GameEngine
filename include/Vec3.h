
#pragma once

#include <cmath>

namespace RT
{
    struct Vec3
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;

        constexpr Vec3() = default;
        constexpr Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

        [[nodiscard]] constexpr Vec3 operator+(const Vec3& other) const { return { x + other.x, y + other.y, z + other.z }; }
        [[nodiscard]] constexpr Vec3 operator-(const Vec3& other) const { return { x - other.x, y - other.y, z - other.z }; }
        [[nodiscard]] constexpr Vec3 operator-() const                 { return { -x, -y, -z }; }
        [[nodiscard]] constexpr Vec3 operator*(float scalar) const     { return { x * scalar, y * scalar, z * scalar }; }
        [[nodiscard]] constexpr Vec3 operator*(const Vec3& other) const{ return { x * other.x, y * other.y, z * other.z }; }
        [[nodiscard]] constexpr Vec3 operator/(float scalar) const     { return { x / scalar, y / scalar, z / scalar }; }

        constexpr Vec3& operator+=(const Vec3& other) { x += other.x; y += other.y; z += other.z; return *this; }

        [[nodiscard]] constexpr float Dot(const Vec3& other) const
        {
            return x * other.x + y * other.y + z * other.z;
        }

        [[nodiscard]] constexpr Vec3 Cross(const Vec3& other) const
        {
            return { y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x };
        }

        [[nodiscard]] float Length() const { return std::sqrt(Dot(*this)); }

        [[nodiscard]] Vec3 Normalized() const
        {
            const float len = Length();
            return len < 1e-8f ? Vec3{} : *this / len;
        }
    };

    [[nodiscard]] constexpr Vec3 operator*(float scalar, const Vec3& v) { return v * scalar; }
}
